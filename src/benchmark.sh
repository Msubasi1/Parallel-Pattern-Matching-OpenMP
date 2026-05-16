#!/bin/bash

if [ ! -f "sequential_matcher" ] || [ ! -f "parallel_static" ] || [ ! -f "parallel_dynamic" ]; then
    echo "programs not compile"
    exit 1
fi

# Create results directory 
mkdir -p ../results

# Output file
RESULTS="../results/benchmark_results.txt"


# Get system information
#echo "System Information:" >> $RESULTS
#echo "  CPU: $(sysctl -n machdep.cpu.brand_string)" >> $RESULTS
#echo "  Cores: $(sysctl -n hw.ncpu)" >> $RESULTS
#echo "  Memory: $(sysctl -n hw.memsize | awk '{print $1/1073741824 " GB"}')" >> $RESULTS
#echo "" >> $RESULTS

# thread counts
thread_counts=(1 2 4 8)

# chunk sizes for dynamic 
chunk_sizes=(5 10 20 50)


# Test Sequential Version
echo "Running sequential matcher"
./sequential_matcher | tee -a $RESULTS
echo "" >> $RESULTS

# test parallel static
for threads in "${thread_counts[@]}"; do
    if [ $threads -eq 1 ]; then
        continue  # skip 1 thread for parallel versions
    fi
    
    echo "Running with ${threads} threads"
    export OMP_NUM_THREADS=$threads
    ./parallel_static | tee -a $RESULTS
    echo "" >> $RESULTS
done

# test parallel dynamic 
for threads in "${thread_counts[@]}"; do
    if [ $threads -eq 1 ]; then
        continue  # Skip a thread for parallel versions
    fi
    
    for chunk in "${chunk_sizes[@]}"; do
        echo "Running with ${threads} threads chunk size ${chunk}"
        export OMP_NUM_THREADS=$threads
        ./parallel_dynamic $chunk | tee -a $RESULTS
        echo "" >> $RESULTS
    done
done

echo ""
echo "benchmark complete"
