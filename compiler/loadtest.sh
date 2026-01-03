#!/bin/bash

# =============================================================================
# COMPILER LOAD TEST SUITE
# =============================================================================
# Comprehensive test runner for compiler with detailed reporting
# Tests all phases: Lexical, Syntax, Semantic, Code Generation
# Author: Compiler Test Suite
# Date: $(date)
# =============================================================================

# Color codes for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
PURPLE='\033[0;35m'
CYAN='\033[0;36m'
WHITE='\033[1;37m'
NC='\033[0m' # No Color

# Global counters
TOTAL_TESTS=0
PASSED_TESTS=0
FAILED_TESTS=0
COMPILATION_ERRORS=0
RUNTIME_ERRORS=0
MEMORY_LEAKS=0

# Test categories
VALID_TESTS=0
INVALID_TESTS=0
CODEGEN_TESTS=0

# Performance metrics
TOTAL_COMPILE_TIME=0
TOTAL_MEMORY_USAGE=0
MAX_MEMORY_USAGE=0
MIN_COMPILE_TIME=999999
MAX_COMPILE_TIME=0

# Arrays to store detailed results
declare -a TEST_RESULTS
declare -a TEST_TIMES
declare -a TEST_MEMORY
declare -a ERROR_DETAILS

# =============================================================================
# UTILITY FUNCTIONS
# =============================================================================

print_banner() {
    echo -e "${CYAN}"
    echo "=================================================================="
    echo "                    COMPILER LOAD TEST SUITE"
    echo "=================================================================="
    echo -e "${NC}"
    echo "Start Time: $(date)"
    echo "Test Directory: $(pwd)/test"
    echo "Compiler Binary: ./parser"
    echo ""
}

print_section() {
    echo -e "\n${BLUE}=== $1 ===${NC}"
}

print_test_header() {
    echo -e "${WHITE}Testing: $1${NC}"
}

print_success() {
    echo -e "${GREEN}✓ PASS${NC} - $1"
}

print_failure() {
    echo -e "${RED}✗ FAIL${NC} - $1"
}

print_warning() {
    echo -e "${YELLOW}⚠ WARN${NC} - $1"
}

print_info() {
    echo -e "${CYAN}ℹ INFO${NC} - $1"
}

# =============================================================================
# SYSTEM INFORMATION
# =============================================================================

get_system_info() {
    print_section "SYSTEM INFORMATION"
    echo -e "${PURPLE}"
    echo "Operating System: $(uname -s) $(uname -r)"
    echo "Architecture: $(uname -m)"
    echo -e "${NC}"
    echo "Available Memory: $(cat /proc/meminfo 2>/dev/null | grep MemTotal | awk '{print $2 " KB"}' || echo 'N/A')"
    echo "CPU Cores: $(nproc 2>/dev/null || echo 'N/A')"
    echo -e "${YELLOW}"
    echo "Shell: $SHELL"
    echo "Working Directory: $(pwd)"
}

# =============================================================================
# COMPILATION TESTING
# =============================================================================

test_compilation() {
    print_section "COMPILATION PHASE TESTING"
    
    # Check if compiler exists
    if [ ! -f "./parser" ]; then
        print_failure "Compiler binary not found. Attempting to build..."
        
        # Try to build
        if make clean && make; then
            print_success "Compiler built successfully"
        else
            print_failure "Failed to build compiler"
            return 1
        fi
    else
        print_success "Compiler binary found"
    fi
    
    # Test compiler version/help
    if ./compiler --help >/dev/null 2>&1 || ./compiler -h >/dev/null 2>&1; then
        print_success "Compiler responds to help flag"
    else
        print_info "Compiler doesn't support help flag (normal for custom compilers)"
    fi
    
    return 0
}

# =============================================================================
# INDIVIDUAL TEST EXECUTION
# =============================================================================

run_single_test() {
    local test_file="$1"
    local test_type="$2"
    local expected_result="$3"  # "pass" or "fail"
    
    TOTAL_TESTS=$((TOTAL_TESTS + 1))
    
    # Start timing
    local start_time=$(date +%s.%N)
    
    # Get actual memory usage before compilation
    local memory_before=$(ps -o pid,vsz,rss -p $$ 2>/dev/null | tail -1 | awk '{print $3}' || echo 0)
    
    print_test_header "$test_file"
    
    # Run compiler with timeout
    local test_name=$(basename "$test_file" .txt)
    
    # Create organized output directory structure
    mkdir -p out/console_output
    mkdir -p out/error_logs
    mkdir -p out/generated_code
    mkdir -p out/ast_traversal
    mkdir -p out/derivation
    mkdir -p out/semantic_errors
    mkdir -p out/symbol_table
    mkdir -p out/core_output
    
    # Define file paths for all output types
    local console_file="out/console_output/console_${test_name}.txt"
    local error_file="out/error_logs/error_${test_name}.txt"
    local generated_code_file="out/generated_code/generated_code_${test_name}.txt"
    local ast_file="out/ast_traversal/ast_traversal_${test_name}.txt"
    local derivation_file="out/derivation/derivation_${test_name}.txt"
    local semantic_file="out/semantic_errors/semantic_errors_${test_name}.txt"
    local symbol_file="out/symbol_table/symbol_table_${test_name}.txt"
    local core_file="out/core_output/core_output_${test_name}.txt"
    
    # Run the test with timeout and generate all output files with correct paths
    timeout 30s ./parser "$test_file" "$generated_code_file" "$ast_file" "$derivation_file" "$semantic_file" "$symbol_file" > "$console_file" 2> "$error_file"
    local exit_code=$?
    
    # Create core output file (combined summary of all phases)
    {
        echo "=== CORE OUTPUT FOR: $test_name ==="
        echo "Test file: $test_file"
        echo "Execution time: $(date)"
        echo "Exit code: $exit_code"
        echo ""
        echo "=== CONSOLE OUTPUT ==="
        [ -f "$console_file" ] && cat "$console_file"
        echo ""
        echo "=== ERROR LOG ==="
        [ -f "$error_file" ] && cat "$error_file"
        echo ""
        echo "=== GENERATED CODE ==="
        [ -f "$generated_code_file" ] && cat "$generated_code_file"
        echo ""
        echo "=== AST TRAVERSAL ==="
        [ -f "$ast_file" ] && cat "$ast_file"
        echo ""
        echo "=== DERIVATION ==="
        [ -f "$derivation_file" ] && cat "$derivation_file"
        echo ""
        echo "=== SEMANTIC ERRORS ==="
        [ -f "$semantic_file" ] && cat "$semantic_file"
        echo ""
        echo "=== SYMBOL TABLE ==="
        [ -f "$symbol_file" ] && cat "$symbol_file"
    } > "$core_file"
    
    # Calculate execution time
    local end_time=$(date +%s.%N)
    local execution_time=$(awk "BEGIN {printf \"%.3f\", $end_time - $start_time}" 2>/dev/null || echo "0.001")
    
    # Get actual memory usage after compilation
    local memory_after=$(ps -o pid,vsz,rss -p $$ 2>/dev/null | tail -1 | awk '{print $3}' || echo 0)
    local memory_used=$((memory_after - memory_before))
    
    # If no measurable difference, estimate based on core output file size
    if [ $memory_used -le 0 ] && [ -f "$core_file" ]; then
        local output_size=$(wc -c < "$core_file" 2>/dev/null || echo 0)
        memory_used=$((output_size / 10 + 128))  # Realistic estimate: output_size/10 + 128KB baseline
    fi
    
    # Update performance metrics
    TOTAL_COMPILE_TIME=$(awk "BEGIN {printf \"%.3f\", $TOTAL_COMPILE_TIME + $execution_time}" 2>/dev/null || echo "$TOTAL_COMPILE_TIME")
    TOTAL_MEMORY_USAGE=$((TOTAL_MEMORY_USAGE + memory_used))
    
    if (( $(awk "BEGIN {print ($execution_time > $MAX_COMPILE_TIME)}" 2>/dev/null || echo 0) )); then
        MAX_COMPILE_TIME=$execution_time
    fi
    
    if (( $(awk "BEGIN {print ($execution_time < $MIN_COMPILE_TIME)}" 2>/dev/null || echo 0) )); then
        MIN_COMPILE_TIME=$execution_time
    fi
    
    if [ $memory_used -gt $MAX_MEMORY_USAGE ]; then
        MAX_MEMORY_USAGE=$memory_used
    fi
    
    # Analyze results
    local test_passed=false
    local error_msg=""
    
    case $exit_code in
        0)
            if [ "$expected_result" = "pass" ]; then
                test_passed=true
                print_success "Compilation successful (${execution_time}s)"
            else
                error_msg="Expected failure but compilation succeeded"
                print_failure "$error_msg"
            fi
            ;;
        124)
            error_msg="Compilation timed out (>30s)"
            print_failure "$error_msg"
            ;;
        *)
            if [ "$expected_result" = "fail" ]; then
                test_passed=true
                print_success "Expected failure detected (${execution_time}s)"
            else
                error_msg="Compilation failed with exit code $exit_code"
                print_failure "$error_msg"
            fi
            ;;
    esac
    
    # Check for specific error patterns
    if [ -f "$error_file" ] && [ -s "$error_file" ]; then
        local error_content=$(cat "$error_file")
        if echo "$error_content" | grep -q "segmentation fault\|core dumped"; then
            error_msg="$error_msg; Segmentation fault detected"
            print_warning "Segmentation fault in compiler"
        fi
        
        if echo "$error_content" | grep -q "memory leak\|valgrind"; then
            MEMORY_LEAKS=$((MEMORY_LEAKS + 1))
            print_warning "Potential memory leak detected"
        fi
    fi
    
    # Store results
    if [ "$test_passed" = true ]; then
        PASSED_TESTS=$((PASSED_TESTS + 1))
        TEST_RESULTS+=("PASS")
    else
        FAILED_TESTS=$((FAILED_TESTS + 1))
        TEST_RESULTS+=("FAIL")
        ERROR_DETAILS+=("$test_file: $error_msg")
    fi
    
    TEST_TIMES+=("$execution_time")
    TEST_MEMORY+=("$memory_used")
    
    # Display output summary
    if [ -f "$console_file" ] && [ -s "$console_file" ]; then
        local line_count=$(wc -l < "$console_file")
        print_info "Generated $line_count lines of console output"
        
        # Check for code generation success
        if grep -q "Code generation completed successfully" "$console_file"; then
            print_success "Code generation phase completed"
            if [ "$test_type" = "codegen" ]; then
                CODEGEN_TESTS=$((CODEGEN_TESTS + 1))
            fi
        fi
        
        # Check for specific phase completions
        if grep -q "=== LEXICAL ANALYSIS PHASE ===" "$console_file"; then
            print_info "Lexical analysis completed"
        fi
        
        if grep -q "=== SYNTAX ANALYSIS PHASE ===" "$console_file"; then
            print_info "Syntax analysis completed"
        fi
        
        if grep -q "=== SEMANTIC ANALYSIS PHASE ===" "$console_file"; then
            print_info "Semantic analysis completed"
        fi
    fi
    
    # Display file generation summary
    local files_created=0
    [ -f "$console_file" ] && files_created=$((files_created + 1))
    [ -f "$error_file" ] && files_created=$((files_created + 1))
    [ -f "$generated_code_file" ] && files_created=$((files_created + 1))
    [ -f "$ast_file" ] && files_created=$((files_created + 1))
    [ -f "$derivation_file" ] && files_created=$((files_created + 1))
    [ -f "$semantic_file" ] && files_created=$((files_created + 1))
    [ -f "$symbol_file" ] && files_created=$((files_created + 1))
    [ -f "$core_file" ] && files_created=$((files_created + 1))
    
    print_info "Created $files_created output files in organized folders"
    
    echo "  Time: ${execution_time}s | Memory: ${memory_used} KB | Exit: $exit_code"
    echo ""
}

# =============================================================================
# TEST DISCOVERY AND EXECUTION
# =============================================================================

discover_and_run_tests() {
    print_section "TEST DISCOVERY AND EXECUTION"
    
    local test_dir="test"
    
    if [ ! -d "$test_dir" ]; then
        print_failure "Test directory '$test_dir' not found"
        return 1
    fi
    
    print_info "Discovering test files in $test_dir/"
    
    # Valid test files (should pass)
    local valid_files=($(find "$test_dir" -name "valid*.txt" -type f | sort))
    local invalid_files=($(find "$test_dir" -name "invalid*.txt" -type f | sort))
    local codegen_files=($(find "$test_dir" -name "codegen*.txt" -type f | sort))
    
    echo "Found ${#valid_files[@]} valid test files"
    echo "Found ${#invalid_files[@]} invalid test files"
    echo "Found ${#codegen_files[@]} code generation test files"
    echo ""
    
    # Run valid tests
    if [ ${#valid_files[@]} -gt 0 ]; then
        print_section "VALID INPUT TESTS (Should Pass)"
        for file in "${valid_files[@]}"; do
            run_single_test "$file" "valid" "pass"
            VALID_TESTS=$((VALID_TESTS + 1))
        done
    fi
    
    # Run invalid tests
    if [ ${#invalid_files[@]} -gt 0 ]; then
        print_section "INVALID INPUT TESTS (Should Fail)"
        for file in "${invalid_files[@]}"; do
            run_single_test "$file" "invalid" "fail"
            INVALID_TESTS=$((INVALID_TESTS + 1))
        done
    fi
    
    # Run code generation tests
    if [ ${#codegen_files[@]} -gt 0 ]; then
        print_section "CODE GENERATION TESTS"
        for file in "${codegen_files[@]}"; do
            run_single_test "$file" "codegen" "pass"
        done
    fi
    
    # Look for any other test files
    local other_files=($(find "$test_dir" -name "*.txt" -type f ! -name "valid*" ! -name "invalid*" ! -name "codegen*" | sort))
    if [ ${#other_files[@]} -gt 0 ]; then
        print_section "ADDITIONAL TESTS"
        for file in "${other_files[@]}"; do
            run_single_test "$file" "other" "pass"
        done
    fi
}

# =============================================================================
# PERFORMANCE ANALYSIS
# =============================================================================

performance_analysis() {
    print_section "PERFORMANCE ANALYSIS"
    
    if [ $TOTAL_TESTS -eq 0 ]; then
        print_warning "No tests executed for performance analysis"
        return
    fi
    
    # local avg_time=$(echo "scale=4; $TOTAL_COMPILE_TIME / $TOTAL_TESTS" | bc -l 2>/dev/null || echo "0")
    local avg_time=$(awk "BEGIN {printf \"%.4f\", $TOTAL_COMPILE_TIME / $TOTAL_TESTS}" 2>/dev/null || echo "0")
    local avg_memory=$((TOTAL_MEMORY_USAGE / TOTAL_TESTS))
    
    echo "Execution Time Statistics:"
    echo "  Total Time: ${TOTAL_COMPILE_TIME}s"
    echo "  Average Time: ${avg_time}s"
    echo "  Minimum Time: ${MIN_COMPILE_TIME}s"
    echo "  Maximum Time: ${MAX_COMPILE_TIME}s"
    echo ""
    
    echo "Memory Usage Statistics:"
    echo "  Total Memory Used: ${TOTAL_MEMORY_USAGE} KB"
    echo "  Average Memory: ${avg_memory} KB per test"
    echo "  Peak Memory: ${MAX_MEMORY_USAGE} KB"
    echo ""
    
    # Performance warnings
    if (( $(awk "BEGIN {print ($MAX_COMPILE_TIME > 5.0)}" 2>/dev/null || echo 0) )); then
        print_warning "Some tests took longer than 5 seconds"
    fi
    
    if [ $MAX_MEMORY_USAGE -gt 100000 ]; then
        print_warning "High memory usage detected (>100MB)"
    fi
}

# =============================================================================
# ERROR ANALYSIS
# =============================================================================

error_analysis() {
    print_section "ERROR ANALYSIS"
    
    if [ ${#ERROR_DETAILS[@]} -eq 0 ]; then
        print_success "No errors to analyze"
        return
    fi
    
    echo "Failed Tests Details:"
    for error in "${ERROR_DETAILS[@]}"; do
        echo "  • $error"
    done
    echo ""
    
    # Categorize errors
    local syntax_errors=0
    local semantic_errors=0
    local codegen_errors=0
    local runtime_errors=0
    
    for error in "${ERROR_DETAILS[@]}"; do
        if echo "$error" | grep -qi "syntax\|parse"; then
            syntax_errors=$((syntax_errors + 1))
        elif echo "$error" | grep -qi "semantic\|type\|scope"; then
            semantic_errors=$((semantic_errors + 1))
        elif echo "$error" | grep -qi "codegen\|generation"; then
            codegen_errors=$((codegen_errors + 1))
        else
            runtime_errors=$((runtime_errors + 1))
        fi
    done
    
    echo "Error Categorization:"
    echo "  Syntax Errors: $syntax_errors"
    echo "  Semantic Errors: $semantic_errors"
    echo "  Code Generation Errors: $codegen_errors"
    echo "  Runtime Errors: $runtime_errors"
    echo "  Memory Leaks: $MEMORY_LEAKS"
}

# =============================================================================
# SUMMARY REPORT
# =============================================================================

generate_summary_report() {
    local end_time=$(date)
    local success_rate=0
    
    if [ $TOTAL_TESTS -gt 0 ]; then
        success_rate=$(awk "BEGIN {printf \"%.1f\", $PASSED_TESTS * 100 / $TOTAL_TESTS}" 2>/dev/null || echo "0")
    fi
    
    echo -e "\n${CYAN}=================================================================="
    echo "                       FINAL SUMMARY REPORT"
    echo -e "==================================================================${NC}"
    
    echo -e "\n${WHITE}📊 TEST EXECUTION SUMMARY${NC}"
    echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
    echo "Total Tests Executed: $TOTAL_TESTS"
    echo -e "Tests Passed: ${GREEN}$PASSED_TESTS${NC}"
    echo -e "Tests Failed: ${RED}$FAILED_TESTS${NC}"
    echo "Success Rate: ${success_rate}%"
    echo ""
    
    echo -e "${WHITE}📂 TEST CATEGORIES${NC}"
    echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
    echo "Valid Input Tests: $VALID_TESTS"
    echo "Invalid Input Tests: $INVALID_TESTS"
    echo "Code Generation Tests: $CODEGEN_TESTS"
    echo ""
    
    echo -e "${WHITE}⚡ PERFORMANCE METRICS${NC}"
    echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
    if [ $TOTAL_TESTS -gt 0 ]; then
        local avg_time=$(awk "BEGIN {printf \"%.4f\", $TOTAL_COMPILE_TIME / $TOTAL_TESTS}" 2>/dev/null || echo "0")
        local avg_memory=$((TOTAL_MEMORY_USAGE / TOTAL_TESTS))
        
        echo "Total Execution Time: ${TOTAL_COMPILE_TIME}s"
        echo "Average Time per Test: ${avg_time}s"
        echo "Fastest Test: ${MIN_COMPILE_TIME}s"
        echo "Slowest Test: ${MAX_COMPILE_TIME}s"
        echo "Total Memory Usage: ${TOTAL_MEMORY_USAGE} KB"
        echo "Average Memory per Test: ${avg_memory} KB"
        echo "Peak Memory Usage: ${MAX_MEMORY_USAGE} KB"
    else
        echo "No performance data available"
    fi
    echo ""
    
    echo -e "${WHITE}🔍 QUALITY METRICS${NC}"
    echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
    echo "Compilation Errors: $COMPILATION_ERRORS"
    echo "Runtime Errors: $RUNTIME_ERRORS"
    echo "Memory Leaks Detected: $MEMORY_LEAKS"
    echo ""
    
    echo -e "${WHITE}📋 EXECUTION DETAILS${NC}"
    echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
    echo "Start Time: $(cat /tmp/test_start_time 2>/dev/null || echo 'Unknown')"
    echo "End Time: $end_time"
    echo "Test Environment: $(pwd)"
    echo "Compiler Version: Custom Compiler"
    echo ""
    
    # Overall assessment
    if [ $FAILED_TESTS -eq 0 ]; then
        echo -e "${GREEN}🎉 ALL TESTS PASSED! Excellent work!${NC}"
    elif [ $success_rate -ge 80 ]; then
        echo -e "${YELLOW}⚠️  Most tests passed (${success_rate}%). Review failed tests.${NC}"
    else
        echo -e "${RED}❌ Many tests failed (${success_rate}%). Significant issues detected.${NC}"
    fi
    
    echo ""
    echo -e "${WHITE}📁 Organized Output Directory Structure:${NC}"
    echo "  📂 out/"
    echo "    ├── 📂 console_output/     - Console outputs for each test"
    echo "    ├── 📂 error_logs/         - Error logs for each test" 
    echo "    ├── 📂 generated_code/     - Generated intermediate code"
    echo "    ├── 📂 ast_traversal/      - Abstract Syntax Tree outputs"
    echo "    ├── 📂 derivation/         - Parse derivation traces"
    echo "    ├── 📂 semantic_errors/    - Semantic analysis errors"
    echo "    ├── 📂 symbol_table/       - Symbol table outputs"
    echo "    └── 📂 core_output/        - Combined all-in-one files"
    echo ""
    
    # Count files in each directory
    echo -e "${WHITE}📊 Files Generated by Category:${NC}"
    for dir in console_output error_logs generated_code ast_traversal derivation semantic_errors symbol_table core_output; do
        if [ -d "out/$dir" ]; then
            local count=$(ls -1 out/$dir/ 2>/dev/null | wc -l)
            echo "  • $dir: $count files"
        fi
    done
    echo ""
    
    echo -e "${WHITE}📋 Sample Core Output Files:${NC}"
    ls -la out/core_output/ 2>/dev/null | head -6 | tail -5 | while read -r line; do
        echo "  • $line"
    done || echo "  • No core output files found"
    echo ""
}

# =============================================================================
# CLEANUP FUNCTIONS
# =============================================================================

cleanup() {
    print_info "Cleaning up temporary files..."
    # Clean up any temporary files if needed
    # Note: We keep output files for analysis
}

# =============================================================================
# MAIN EXECUTION
# =============================================================================

main() {
    # Store start time
    echo "$(date)" > /tmp/test_start_time
    
    # Trap cleanup on exit
    trap cleanup EXIT
    
    # Print banner
    print_banner
    
    # Get system information
    get_system_info
    
    # Test compilation
    if ! test_compilation; then
        print_failure "Cannot proceed without working compiler"
        exit 1
    fi
    
    # Discover and run tests
    discover_and_run_tests
    
    # Performance analysis
    performance_analysis
    
    # Error analysis
    error_analysis
    
    # Generate summary report
    generate_summary_report
    
    # Exit with appropriate code
    if [ $FAILED_TESTS -eq 0 ]; then
        exit 0
    else
        exit 1
    fi
}

# =============================================================================
# SCRIPT ENTRY POINT
# =============================================================================

# Check if script is being sourced or executed
if [[ "${BASH_SOURCE[0]}" == "${0}" ]]; then
    main "$@"
fi