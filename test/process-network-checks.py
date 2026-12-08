"""Exercise the reader with real, local TCP sockets and known byte counts."""
import errno
import os
from pathlib import Path
import socket
import subprocess
import sys
import tempfile


SAMPLER = Path(__file__).resolve().parents[1] / 'activity-sampler'
PEER = """
import ctypes
import socket
import sys

assert ctypes.CDLL(None).prctl(15, b"Socket Process", 0, 0, 0) == 0
family = int(sys.argv[1])
address = sys.argv[2]
with socket.socket(family, socket.SOCK_STREAM) as server:
    server.bind((address, 0))
    server.listen()
    print(server.getsockname()[1], flush=True)
    with server.accept()[0] as connection:
        for request in sys.stdin:
            send, receive = map(int, request.split())
            while receive:
                data = connection.recv(receive)
                if not data:
                    raise EOFError()
                receive -= len(data)
            connection.sendall(bytes(send))
"""


def sample(reader, kind='process-network'):
    reader.stdin.write(kind + '\n')
    reader.stdin.flush()
    assert reader.stdout.readline().strip() == 'schema\tactivity-process-network\t1'
    status = reader.stdout.readline().strip().split('\t')
    readings = {}
    for line in reader.stdout:
        fields = line.rstrip('\n').split('\t')
        if fields == ['snapshot-end', kind]:
            return status[1], readings
        assert len(fields) == 7 and fields[0] == 'process-network', fields
        readings[int(fields[1])] = (int(fields[2]), *map(float, fields[3:5]), *map(int, fields[5:]))
    raise AssertionError('TCP sample did not end')


def deliver(connection, peer, sent, received):
    peer.stdin.write(f'{received} {sent}\n')
    peer.stdin.flush()
    connection.sendall(bytes(sent))
    remaining = received
    while remaining:
        chunk = connection.recv(remaining)
        assert chunk
        remaining -= len(chunk)


def check_executable_name(reader, pid, start):
    reader.stdin.write('processes\n')
    reader.stdin.flush()
    name = Path(sys.executable).resolve().name
    rows = set()
    for line in reader.stdout:
        line = line.strip()
        if line == 'snapshot-end\tprocesses':
            break
        if line.startswith(f'process-app\t{pid}\t'):
            rows.add(line)
    assert rows == {f'process-app\t{pid}\t{start}\t{name}'}, rows


def exercise(family, host, reader):
    with subprocess.Popen([sys.executable, '-c', PEER, str(family), host],
                          stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True) as peer:
        try:
            port = int(peer.stdout.readline())
            with socket.create_connection((host, port), timeout=3) as connection:
                deliver(connection, peer, 4096, 8192)
                status, rows = sample(reader, 'process-network-start')
                assert status == 'baseline' and rows[os.getpid()][1:] == (-1, -1, 0, 0)

                deliver(connection, peer, 65536, 32768)
                status, rows = sample(reader)
                own, other = rows[os.getpid()], rows[peer.pid]
                assert status == 'ready' and own[0] > 0 and own[1] > 0 and own[2] > 0, own
                assert own[3:] == (32768, 65536) and other[3:] == (65536, 32768), (own, other)
                check_executable_name(reader, peer.pid, other[0])
                status, rows = sample(reader)
                assert rows[os.getpid()][1:] == (0, 0, 32768, 65536), rows[os.getpid()]

                with subprocess.Popen([sys.executable, '-c', 'import sys; sys.stdin.read()'],
                                      stdin=subprocess.PIPE, pass_fds=(connection.fileno(),)) as holder:
                    try:
                        status, rows = sample(reader, 'process-network-start')
                        assert status == 'baseline' and os.getpid() not in rows and holder.pid not in rows
                    finally:
                        holder.stdin.close()
                sample(reader, 'process-network-start')
                deliver(connection, peer, 8192, 4096)
                _, rows = sample(reader)
                assert rows[os.getpid()][3:] == (4096, 8192)
            _, rows = sample(reader)
            assert rows[os.getpid()][1:] == (0, 0, 4096, 8192)
        finally:
            peer.stdin.close()


with tempfile.TemporaryDirectory(prefix='loadlet-network-') as directory:
    env = dict(os.environ, LC_ALL='C', XDG_STATE_HOME=directory)
    env.pop('OMARCHY_SYSTEM_STATS_PROC_PATH', None)
    with subprocess.Popen([str(SAMPLER), '--activity-reader'], env=env, text=True,
                          stdin=subprocess.PIPE, stdout=subprocess.PIPE) as reader:
        try:
            exercise(socket.AF_INET, '127.0.0.1', reader)
            try:
                with socket.socket(socket.AF_INET6, socket.SOCK_STREAM) as probe:
                    probe.bind(('::1', 0))
            except OSError as error:
                if error.errno not in {errno.EAFNOSUPPORT, errno.EADDRNOTAVAIL}:
                    raise
                print('IPv6 loopback unavailable')
            else:
                exercise(socket.AF_INET6, '::1', reader)
        finally:
            reader.stdin.close()
    assert not list(Path(directory).iterdir())
print('PASS process TCP: direction, rate, baseline, reset, shared ownership and closed socket')
