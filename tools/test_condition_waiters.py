"""One waiting side for each condition variable.

The console's thread library loses a signal when a thread signals a condition
and then waits on the same one (host_console_condition.h). Two threads that
hand work to each other therefore need two conditions.
"""
import re
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SUFFIXES = {'.cpp', '.c', '.h', '.hpp', '.inc'}
KEYWORDS = {'if', 'for', 'while', 'switch', 'catch', 'return', 'sizeof'}
# Two functions, but one thread.
ONE_THREAD = {('renegade_async_log.h', 'data_'): {'Run', 'Timed_Wait'}}

PROGRAM = r'''
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>
static pthread_mutex_t guard = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t first = PTHREAD_COND_INITIALIZER, second = PTHREAD_COND_INITIALIZER;
static pthread_cond_t *work = &first, *finished = &first;
static bool job, done;
static std::atomic<int> rounds;
static void *Worker(void *) {
	pthread_mutex_lock(&guard);
	for (;;) {
		if (!job || done) { pthread_cond_wait(work, &guard); continue; }
		pthread_mutex_unlock(&guard);
		usleep(rounds * 37 % 700);
		pthread_mutex_lock(&guard);
		done = true;
		pthread_cond_broadcast(finished);
	}
}
static void *Watch(void *) {
	for (int last = -1;; last = rounds) {
		sleep(2);
		if (last == rounds) { puts("hang"); fflush(stdout); _exit(3); }
	}
}
int main(int count, char **) {
	if (count > 1) finished = &second;
	pthread_t thread;
	pthread_create(&thread, nullptr, Worker, nullptr);
	pthread_create(&thread, nullptr, Watch, nullptr);
	for (; rounds < 5000; ++rounds) {
		pthread_mutex_lock(&guard);
		job = true;
		pthread_cond_broadcast(work);
		while (!done) pthread_cond_wait(finished, &guard);
		job = done = false;
		pthread_mutex_unlock(&guard);
	}
	puts("passed");
	fflush(stdout);
	_exit(0);
}
'''


def without_comments(text):
    """Comments, strings and characters become blanks of the same length."""
    pattern = r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\''
    return re.sub(pattern, lambda found: re.sub(r'[^\n]', ' ', found.group()), text, flags=re.S)


def waits(text):
    """(condition, function, line) of each wait."""
    text = without_comments(text)
    found, functions, start = [], [], 0
    wait = re.compile(r'pthread_cond_(?:timed)?wait\s*\(\s*&?\s*([\w.>\[\]-]+)')
    for mark in re.finditer(r'[{};]|pthread_cond_(?:timed)?wait\s*\(', text):
        if mark.group() == '{':
            head = re.search(r'([\w~]+)\s*\([^;{}]*\)\s*(?:const|override|final|noexcept|\s)*$', text[start:mark.start()])
            functions.append(head.group(1) if head and head.group(1) not in KEYWORDS else None)
        elif mark.group() == '}':
            if functions:
                functions.pop()
        elif mark.group() != ';':
            name = next((name for name in reversed(functions) if name), None)
            condition = wait.match(text, mark.start())
            found.append((re.split(r'\.|->', condition.group(1))[-1] if condition else '?', name,
                          text.count('\n', 0, mark.start()) + 1))
            continue
        start = mark.end()
    return found


def faults(name, text):
    """What the rule finds in one file."""
    result = []
    if re.search(r'\bcondition_variable(?:_any)?\b', without_comments(text)):
        result.append(f'{name}: std::condition_variable')
    sides = {}
    for condition, function, line in waits(text):
        sides.setdefault(condition, {})[function] = line
    for condition, functions in sides.items():
        if len(functions) > 1 and set(functions) != ONE_THREAD.get((name, condition)):
            places = ', '.join(f'{function} (line {line})' for function, line in functions.items())
            result.append(f'{name}: {condition} has several waiting sides: {places}')
    return result


class ConditionWaiterTests(unittest.TestCase):
    def test_port_has_one_waiting_side_for_each_condition(self):
        found, seen = [], 0
        for path in sorted((ROOT / 'port').rglob('*')):
            parts = path.relative_to(ROOT / 'port').parts
            if path.suffix not in SUFFIXES or 'upstream' in parts or not path.is_file():
                continue
            text = path.read_text(encoding='latin-1')
            seen += len(waits(text))
            found += faults(path.name, text)
        self.assertGreater(seen, 4, 'the search has to see the waits of the port')
        self.assertEqual(found, [])

    def test_the_search_sees_the_pattern(self):
        shared = '''
            void Reader::Run() { while (!stop) { if (!job) { pthread_cond_wait(&changed, &guard); continue; } } }
            bool Collect(bool wait) const
            { while (wait && !done) pthread_cond_wait(&changed, &guard); return true; }'''
        self.assertEqual(len(faults('a.h', shared)), 1)
        self.assertEqual(faults('a.h', shared.replace('&changed', '&work', 1)), [])
        self.assertEqual(len(faults('a.h', shared.replace('&changed', '&work', 1) + 'std::condition_variable c;')), 1)
        self.assertEqual(faults('a.h', '// std::condition_variable'), [])

    def test_one_condition_hangs_and_two_do_not(self):
        with tempfile.TemporaryDirectory(prefix='renegade-condition-') as folder:
            source, program = Path(folder) / 'waiters.cpp', Path(folder) / 'waiters'
            source.write_text(PROGRAM)
            subprocess.run(['c++', '-std=gnu++17', '-O2', '-Wall', '-Wextra', '-pthread', '-include',
                            str(ROOT / 'tools/host_console_condition.h'), str(source), '-o', str(program)], check=True)
            one = subprocess.run([str(program)], capture_output=True, text=True, timeout=120)
            two = subprocess.run([str(program), 'two'], capture_output=True, text=True, timeout=120)
        self.assertEqual((one.returncode, one.stdout), (3, 'hang\n'), 'the model no longer shows the fault')
        self.assertEqual((two.returncode, two.stdout), (0, 'passed\n'))


if __name__ == '__main__':
    unittest.main()
