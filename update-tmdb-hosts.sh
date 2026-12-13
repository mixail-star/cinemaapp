#!/usr/bin/env bash
# update-tmdb-hosts.sh
# Находит актуальные IP-адреса TMDB через публичные DNS и обновляет /etc/hosts.
#
# Использование:
#   sudo ./update-tmdb-hosts.sh             # один раз обновить
#   sudo ./update-tmdb-hosts.sh --install   # установить таймер systemd (каждые 30 минут)
#   sudo ./update-tmdb-hosts.sh --uninstall # удалить таймер и записи из /etc/hosts

set -u

DOMAINS=("api.themoviedb.org" "image.tmdb.org")
DNS_SERVERS=("1.1.1.1" "8.8.8.8" "9.9.9.9")
HOSTS_FILE="/etc/hosts"
BEGIN_MARK="# BEGIN tmdb-hosts (auto)"
END_MARK="# END tmdb-hosts (auto)"
SCRIPT_PATH="/usr/local/bin/update-tmdb-hosts.sh"

log() { echo "[$(date '+%F %T')] $*"; }

if [[ $EUID -ne 0 ]]; then
    echo "Запустите через sudo: sudo $0 $*" >&2
    exit 1
fi

remove_block() {
    # удаляем наш блок из файла
    sed -i "/^${BEGIN_MARK}\$/,/^${END_MARK}\$/d" "$HOSTS_FILE"
}

if [[ "${1:-}" == "--install" ]]; then
    install -m 755 "$0" "$SCRIPT_PATH"
    cat > /etc/systemd/system/update-tmdb-hosts.service <<EOF
[Unit]
Description=Update TMDB IPs in /etc/hosts
After=network-online.target
Wants=network-online.target

[Service]
Type=oneshot
ExecStart=$SCRIPT_PATH
EOF
    cat > /etc/systemd/system/update-tmdb-hosts.timer <<EOF
[Unit]
Description=Periodically update TMDB IPs in /etc/hosts

[Timer]
OnBootSec=1min
OnUnitActiveSec=30min

[Install]
WantedBy=timers.target
EOF
    systemctl daemon-reload
    systemctl enable --now update-tmdb-hosts.timer
    systemctl start update-tmdb-hosts.service
    log "Таймер установлен. Скрипт скопирован в $SCRIPT_PATH"
    exit 0
fi

if [[ "${1:-}" == "--uninstall" ]]; then
    systemctl disable --now update-tmdb-hosts.timer 2>/dev/null
    rm -f /etc/systemd/system/update-tmdb-hosts.service \
          /etc/systemd/system/update-tmdb-hosts.timer "$SCRIPT_PATH"
    systemctl daemon-reload
    remove_block
    log "Таймер удалён, записи из $HOSTS_FILE убраны."
    exit 0
fi

# Получить список IPv4 для домена через публичные DNS
resolve_ipv4() {
    local domain="$1" server out
    for server in "${DNS_SERVERS[@]}"; do
        if command -v dig >/dev/null 2>&1; then
            out=$(dig +short +time=3 +tries=1 A "$domain" @"$server" 2>/dev/null \
                  | grep -E '^[0-9]+\.[0-9]+\.[0-9]+\.[0-9]+$')
        else
            out=$(nslookup "$domain" "$server" 2>/dev/null \
                  | awk '/^Address: [0-9.]+$/ {print $2}')
        fi
        # отбрасываем заглушки
        out=$(echo "$out" | grep -v -E '^(127\.|0\.0\.0\.0)')
        if [[ -n "$out" ]]; then
            echo "$out"
            return 0
        fi
    done
    return 1
}

# Проверить, что к IP реально можно подключиться по HTTPS
ip_works() {
    local domain="$1" ip="$2"
    curl -s -o /dev/null --connect-timeout 5 --max-time 8 \
         --resolve "${domain}:443:${ip}" "https://${domain}/" 2>/dev/null
}

NEW_BLOCK="$BEGIN_MARK"$'\n'
FOUND_ANY=0

for domain in "${DOMAINS[@]}"; do
    ips=$(resolve_ipv4 "$domain") || { log "Не удалось получить IP для $domain"; continue; }
    chosen=""
    for ip in $ips; do
        if ip_works "$domain" "$ip"; then
            chosen="$ip"
            break
        fi
    done
    if [[ -z "$chosen" ]]; then
        log "Ни один IP для $domain не ответил, пропускаю"
        continue
    fi
    log "$domain -> $chosen"
    NEW_BLOCK+="${chosen} ${domain}"$'\n'
    FOUND_ANY=1
done

NEW_BLOCK+="$END_MARK"

if [[ $FOUND_ANY -eq 0 ]]; then
    log "Ничего не найдено, $HOSTS_FILE не изменён."
    exit 1
fi

# Если блок уже актуален, ничего не делаем
CURRENT_BLOCK=$(sed -n "/^${BEGIN_MARK}\$/,/^${END_MARK}\$/p" "$HOSTS_FILE")
if [[ "$CURRENT_BLOCK" == "$NEW_BLOCK" ]]; then
    log "Записи уже актуальны."
    exit 0
fi

cp -a "$HOSTS_FILE" "${HOSTS_FILE}.bak"

# Убираем наш старый блок и ручные строки для этих доменов (например, добавленные через echo)
remove_block
for domain in "${DOMAINS[@]}"; do
    sed -i -E "/^[0-9.]+[[:space:]]+${domain//./\\.}[[:space:]]*\$/d" "$HOSTS_FILE"
done

printf '\n%s\n' "$NEW_BLOCK" >> "$HOSTS_FILE"

command -v resolvectl >/dev/null 2>&1 && resolvectl flush-caches 2>/dev/null
log "$HOSTS_FILE обновлён (резервная копия: ${HOSTS_FILE}.bak)"
