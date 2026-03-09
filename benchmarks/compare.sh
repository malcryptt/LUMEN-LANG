#!/usr/bin/env bash
# benchmarks/compare.sh

echo "Comparing Lumen VM vs Python 3 and PyPy 3"

# Create a python equivalent
cat << 'EOF' > bench.py
import time
def fib(n):
    if n <= 1: return n
    return fib(n-1) + fib(n-2)

start = time.time_ns()
result = fib(35)
end = time.time_ns()

elapsed_ms = (end - start) / 1000000
print(f"Python fib(35) result: {result}")
print(f"Python time (ms): {elapsed_ms}")
EOF

echo ""
echo "--- Running python3 ---"
python3 bench.py

echo ""
echo "--- Running pypy3 (if installed) ---"
if command -v pypy3 &> /dev/null; then
    pypy3 bench.py
else
    echo "pypy3 not found, skipping"
fi

echo ""
echo "--- Running Lumen VM ---"
../build/lumen bench.lm

# Clean up
rm bench.py
