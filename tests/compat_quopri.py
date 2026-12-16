"""Проверка совместимости с модулем quopri из стандартной библиотеки Python.

Необязательная проверка, нужен Python 3. Запуск после сборки:
    python tests/compat_quopri.py build/qp
    python tests\\compat_quopri.py build\\Release\\qp.exe      (Windows)

1. Данные, закодированные программой qp, декодирует quopri.
2. Данные, закодированные quopri, декодирует программа qp.
"""

import os
import quopri
import random
import subprocess
import sys
import tempfile


def run(qp, *args):
    subprocess.run([qp, *args], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def main():
    qp = sys.argv[1] if len(sys.argv) > 1 else os.path.join("build", "qp")
    rng = random.Random(2026)
    checks = 0
    with tempfile.TemporaryDirectory() as tmp:
        source = os.path.join(tmp, "data.bin")
        encoded_path = os.path.join(tmp, "data.qp")
        result = os.path.join(tmp, "result.bin")
        for _ in range(300):
            data = bytes(rng.randrange(256) for _ in range(rng.randrange(300)))
            with open(source, "wb") as handle:
                handle.write(data)

            run(qp, "encode", "--binary", "-i", source, "-o", encoded_path)
            with open(encoded_path, "rb") as handle:
                encoded = handle.read()
            assert quopri.decodestring(encoded) == data, "quopri не смог декодировать результат qp"
            assert all(len(line) <= 76 for line in encoded.split(b"\r\n")), "строка длиннее 76 символов"

            with open(encoded_path, "wb") as handle:
                handle.write(quopri.encodestring(data))
            run(qp, "decode", "-i", encoded_path, "-o", result)
            with open(result, "rb") as handle:
                assert handle.read() == quopri.decodestring(quopri.encodestring(data)), "qp не декодировал quopri"
            checks += 3
    print("Совместимость с quopri: пройдено проверок:", checks)


if __name__ == "__main__":
    main()
