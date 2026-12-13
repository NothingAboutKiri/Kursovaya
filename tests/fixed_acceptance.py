import http.cookiejar
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
from urllib.error import HTTPError
from urllib.parse import urlencode
from urllib.request import HTTPCookieProcessor, Request, build_opener


database_url = os.environ.get("COURSEWORK_TEST_DATABASE_URL")
if not database_url:
    print("Требуется пустая база COURSEWORK_TEST_DATABASE_URL")
    sys.exit(77)

console, web = sys.argv[1:3]
password = "test-moderator-password"
token = "test-moderation-token"
env = dict(os.environ, DATABASE_URL=database_url, MOD_PASSWORD=password, MOD_BOT_TOKEN=token,
           MOD_WORDS="damn", SESSION_SECURE="0")


def check(condition, name):
    if not condition:
        raise AssertionError(name)
    print("PASS", name)


def request(opener, base, path, form=None, payload=None, authenticated=False):
    headers = {"Authorization": f"Bearer {token}"} if authenticated else {}
    data = None
    if form is not None:
        data = urlencode(form).encode()
        headers["Content-Type"] = "application/x-www-form-urlencoded"
    if payload is not None:
        data = json.dumps(payload).encode()
        headers["Content-Type"] = "application/json"
    try:
        with opener.open(Request(base + path, data=data, headers=headers), timeout=5) as response:
            return response.status, response.headers, response.read().decode()
    except HTTPError as error:
        return error.code, error.headers, error.read().decode()


with tempfile.TemporaryDirectory(prefix="coursework-board-") as directory:
    server = subprocess.Popen([web, "--port", "0", "--profile", "fixed"], env=env,
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    try:
        line = server.stdout.readline()
        match = re.search(r"http://127\.0\.0\.1:\d+", line)
        if not match:
            raise RuntimeError(server.communicate(timeout=5)[1])
        base = match.group()
        cookies = http.cookiejar.CookieJar()
        browser = build_opener(HTTPCookieProcessor(cookies))
        title = "Тред ' и «кавычки»"
        status, headers, body = request(browser, base, "/")
        check(status == 200 and "default-src 'none'" in headers["Content-Security-Policy"], "CSP")
        check("Доска" in body or "Таверна" in body, "главная страница")

        status, _, _ = request(browser, base, "/thread", form={"subject": title, "body": "Вступление"})
        check(status == 200, "создание треда")
        text = "damn Слово <b>текст</b> и кавычка '"
        status, _, body = request(browser, base, "/reply", form={"thread_id": 1, "body": text})
        check(status == 200 and "&lt;b&gt;текст&lt;/b&gt;" in body
              and "<b>текст</b>" not in body, "сохранение и экранирование ответа")
        check(request(browser, base, "/thread?id=2")[0] == 404, "ответ не является тредом")
        check(request(browser, base, "/reply", form={"thread_id": 2, "body": "Другой текст"})[0] == 404,
              "ответ указывает на начальный пост")
        check(request(browser, base, "/reply")[0] == 405, "проверка метода")
        check(request(browser, base, "/mod")[0] == 401, "доступ к модерации закрыт")
        check(request(browser, base, "/login", form={"password": "other"})[0] == 401, "неверный пароль")
        check(request(browser, base, "/login", form={"password": password})[0] == 200, "вход модератора")
        session = next(cookie for cookie in cookies if cookie.name == "mod_session")
        check(session.has_nonstandard_attr("HttpOnly"), "сессионная cookie HttpOnly")
        check(request(browser, base, "/api/moderation/pending")[0] == 401, "боту нужен отдельный токен")
        check(json.loads(request(browser, base, "/api/moderation/pending", authenticated=True)[2]) == [1, 2],
              "бот получает идентификаторы")
        result = request(browser, base, "/api/moderation/check", payload={"id": 2}, authenticated=True)
        check(result[0] == 200 and json.loads(result[2]) == {"removed": 1}, "серверная модерация")
        check("Помечено" in request(browser, base, "/mod/log")[2], "журнал в браузере")

        commands = [password, "6", "id", "2", "7", "replies", "desc", "9", "10", "0"]
        result = subprocess.run([console, directory], input="\n".join(commands) + "\n",
                                env=env, text=True, capture_output=True, timeout=15)
        check(result.returncode == 0 and "#2 тред=1" in result.stdout
              and "В журнале записей: 1" in result.stdout, "общая база для веба и консоли")
        rows = json.loads((Path(directory) / "moderation.json").read_text(encoding="utf-8"))
        check(len(rows) == 1 and rows[0]["id"] == 2 and rows[0]["body"] == text[4:], "журнал JSON")
    finally:
        server.terminate()
        server.wait(timeout=10)
