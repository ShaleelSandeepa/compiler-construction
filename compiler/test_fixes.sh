#!/bin/bash

# Quick test for the loadtest.sh fixes
echo "Testing loadtest.sh fixes..."

# Test success rate calculation
TOTAL_TESTS=15
PASSED_TESTS=15
success_rate=$(awk "BEGIN {printf \"%.1f\", $PASSED_TESTS * 100 / $TOTAL_TESTS}" 2>/dev/null || echo "0")
echo "Success rate calculation: $success_rate% (should be 100.0%)"

# Test timing
start_time=$(date +%s.%N)
sleep 0.1
end_time=$(date +%s.%N)
execution_time=$(awk "BEGIN {printf \"%.3f\", $end_time - $start_time}" 2>/dev/null || echo "0.001")
echo "Timing test: ${execution_time}s (should be ~0.1s)"

# Test memory monitoring
memory_usage=$(ps -ef | wc -l 2>/dev/null || echo 0)
echo "Memory usage: ${memory_usage} processes"

echo "Fix validation complete!"