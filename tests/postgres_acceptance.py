#!/usr/bin/env python3
"""Проверка двух интерфейсов на выделенной пустой базе PostgreSQL."""
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile
from urllib.error import HTTPError
from urllib.parse import urlencode
from urllib.request import urlopen


database_url = os.environ.get('COURSEWORK_TEST_DATABASE_URL')
if not database_url:
    print('Для теста требуется пустая база COURSEWORK_TEST_DATABASE_URL')
    sys.exit(77)

console, web = sys.argv[1:3]
password = 'test-operator-password'
env = dict(os.environ, DATABASE_URL=database_url, MOD_PASSWORD=password)


def cli(*args, commands=()):
    return subprocess.run([console, *map(str, args)], input='\n'.join(commands) + '\n',
                          text=True, capture_output=True, timeout=15, env=env)


def check(condition, name):
    if not condition:
        raise AssertionError(name)
    print('PASS', name)


def request(base, path, data=None):
    encoded = urlencode(data).encode() if data is not None else None
    try:
        with urlopen(base + path, encoded, timeout=5) as response:
            return response.status, response.read().decode()
    except HTTPError as error:
        return error.code, error.read().decode()


with tempfile.TemporaryDirectory(prefix='coursework-pg-test-') as name:
    root = Path(name)
    legacy = root / 'legacy'
    result = cli('--binary', legacy, commands=(
        password, password, password,
        '2', 'Автор', 'Первый тред', 'Начало обсуждения', 'trip-secret',
        '2', 'Автор', 'Второй тред', 'Другая тема', '',
        '3', '1', 'Гость', 'damn Сохранённый ответ', '',
        '11', '3', '0',
    ))
    check(result.returncode == 0 and 'Удалено слов: 1' in result.stdout, 'legacy fixture')
    file = legacy / 'board.db'
    original = file.read_bytes()
    corrupted = root / 'corrupted.db'
    corrupted.write_bytes(original[:-1] + bytes([original[-1] ^ 1]))
    check(cli('--import-binary', corrupted).returncode != 0, 'bad CRC aborts import')
    imported = cli('--import-binary', file)
    check(imported.returncode == 0 and 'Импортировано записей: 3' in imported.stdout,
          'retry imports all rows after rollback')
    check(file.read_bytes() == original, 'source is preserved')
    check(cli('--import-binary', file).returncode != 0, 'nonempty database rejects another import')

    def run_web():
        return subprocess.Popen([web, '--port', '0', '--data-dir', str(root / 'web')],
                                env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)

    with run_web() as server:
        try:
            start = server.stdout.readline()
            match = re.search(r'http://127\.0\.0\.1:\d+', start)
            check(bool(match) and 'профиль=fixed' in start and 'БД=PostgreSQL' in start,
                  'web uses PostgreSQL and fixed by default')
            base = match.group()
            status, first = request(base, '/thread?id=1')
            check(status == 200 and 'Сохранённый ответ' in first, 'imported reply belongs to thread 1')
            status, second = request(base, '/thread?id=2')
            check(status == 200 and 'Сохранённый ответ' not in second, 'thread 2 has different replies')
            check(request(base, '/thread?id=3')[0] == 404, 'reply ID is not a thread ID')
            check(request(base, '/reply', {'thread_id': 3, 'body': 'Ответ'})[0] == 404,
                  'cannot reply to another reply')
            check(request(base, '/reply', {'thread_id': 2, 'body': 'Текст <метка>'})[0] == 200,
                  'post a new reply in PostgreSQL')
            status, rendered = request(base, '/thread?id=2')
            check(status == 200 and 'Текст &lt;метка&gt;' in rendered, 'fixed escapes user text')

            work = root / 'cli'
            result = cli(work, commands=(password, password, password, '1',
                                         '7', 'replies', 'desc', '9', '10', '0'))
            check(result.returncode == 0 and '#4 тред=2' in result.stdout
                  and 'Во второй файл отобрано: 1' in result.stdout, 'CLI sees web writes and exports')
            report = (work / 'moderation.db').read_bytes()
            check(report[:8] == b'DNDBOARD' and struct.unpack_from('<Q', report, 16)[0] == 1
                  and struct.unpack_from('<QQ', report, 64) == (3, 1),
                  'binary report preserves the flagged reply and its parent ID')
        finally:
            server.terminate()
            server.wait(timeout=10)

    with run_web() as server:
        try:
            start = server.stdout.readline()
            match = re.search(r'http://127\.0\.0\.1:\d+', start)
            check(bool(match) and 'Текст &lt;метка&gt;' in request(match.group(), '/thread?id=2')[1],
                  'PostgreSQL data survives application restart')
        finally:
            server.terminate()
            server.wait(timeout=10)
