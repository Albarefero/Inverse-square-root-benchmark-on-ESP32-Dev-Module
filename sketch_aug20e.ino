#include <Arduino.h>
#include <math.h>
#include <stdint.h>

//Quake
float fast_inv_sqrt(float number) {
  float x2 = number * 0.5f;
  float y = number;
  union {
    float f;
    int32_t i;
  } conv;
  conv.f = y;
  conv.i = 0x5f3759df - (conv.i >> 1);  // Magic number
  y = conv.f;
  // One Newton-Raphson iteration for refinement
  y = y * (1.5f - (x2 * y * y));
  return y;
}

// --- Newton-Raphson using Fast InvSqrt as initial guess ---
float newton_inv_sqrt(float number, int iterations = 2) {
  float y = fast_inv_sqrt(number);  // Start with Fast InvSqrt
  for (int i = 0; i < iterations; i++) {
    y = y * (1.5f - 0.5f * number * y * y);
  }
  return y;
}

float hw_inv_sqrt(float number) {
  return 1.0f / sqrt(number);
}

struct BenchmarkRecord {
  unsigned long timestamp;
  unsigned long std_time;
  unsigned long fast_time;
  unsigned long newton_time;
  float std_speedup;
  float newton_speedup;
  int test_size;
};

const int MAX_RECORDS = 50; 
BenchmarkRecord records[MAX_RECORDS];
int record_count = 0;
int record_index = 0;

void addRecord(unsigned long std_time, unsigned long fast_time, unsigned long newton_time, int test_size) {
  records[record_index].timestamp = millis();
  records[record_index].std_time = std_time;
  records[record_index].fast_time = fast_time;
  records[record_index].newton_time = newton_time;
  records[record_index].std_speedup = (float)std_time / fast_time;
  records[record_index].newton_speedup = (float)std_time / newton_time;
  records[record_index].test_size = test_size;
  
  record_index = (record_index + 1) % MAX_RECORDS;
  if (record_count < MAX_RECORDS) record_count++;
}

void printRuntimeStatistics() {
  if (record_count == 0) {
    Serial.println("No runtime records available.");
    return;
  }
  
  Serial.println("\n=== RUNTIME STATISTICS ===");
  
  float avg_std_time = 0, avg_fast_time = 0, avg_newton_time = 0;
  float avg_fast_speedup = 0, avg_newton_speedup = 0;
  float min_fast_speedup = 1000, max_fast_speedup = 0;
  float min_newton_speedup = 1000, max_newton_speedup = 0;
  
  for (int i = 0; i < record_count; i++) {
    avg_std_time += records[i].std_time;
    avg_fast_time += records[i].fast_time;
    avg_newton_time += records[i].newton_time;
    avg_fast_speedup += records[i].std_speedup;
    avg_newton_speedup += records[i].newton_speedup;
    
    min_fast_speedup = min(min_fast_speedup, records[i].std_speedup);
    max_fast_speedup = max(max_fast_speedup, records[i].std_speedup);
    min_newton_speedup = min(min_newton_speedup, records[i].newton_speedup);
    max_newton_speedup = max(max_newton_speedup, records[i].newton_speedup);
  }
  
  avg_std_time /= record_count;
  avg_fast_time /= record_count;
  avg_newton_time /= record_count;
  avg_fast_speedup /= record_count;
  avg_newton_speedup /= record_count;
  
  Serial.print("Records: "); Serial.println(record_count);
  Serial.print("Average Standard Time: "); Serial.print(avg_std_time); Serial.println(" μs");
  Serial.print("Average Fast Time: "); Serial.print(avg_fast_time); Serial.println(" μs");
  Serial.print("Average Newton Time: "); Serial.print(avg_newton_time); Serial.println(" μs");
  Serial.println();
  Serial.print("Average Fast Speedup: "); Serial.print(avg_fast_speedup, 2); Serial.println("x");
  Serial.print("Fast Speedup Range: "); Serial.print(min_fast_speedup, 2); 
  Serial.print("x - "); Serial.print(max_fast_speedup, 2); Serial.println("x");
  Serial.print("Average Newton Speedup: "); Serial.print(avg_newton_speedup, 2); Serial.println("x");
  Serial.print("Newton Speedup Range: "); Serial.print(min_newton_speedup, 2); 
  Serial.print("x - "); Serial.print(max_newton_speedup, 2); Serial.println("x");
}

void printDetailedRecords() {
  if (record_count == 0) {
    Serial.println("No records to display.");
    return;
  }
  
  Serial.println("\n=== DETAILED RUNTIME RECORDS ===");
  Serial.println("Time(s)\t\tStd(μs)\tFast(μs)\tNewt(μs)\tFast Spd\tNewt Spd\tSize");
  Serial.println("--------------------------------------------------------------------------------");
  
  int start_idx = (record_count == MAX_RECORDS) ? record_index : 0;
  for (int i = 0; i < record_count; i++) {
    int idx = (start_idx + i) % MAX_RECORDS;
    float time_sec = records[idx].timestamp / 1000.0;
    
    Serial.print(time_sec, 1); Serial.print("\t\t");
    Serial.print(records[idx].std_time); Serial.print("\t");
    Serial.print(records[idx].fast_time); Serial.print("\t\t");
    Serial.print(records[idx].newton_time); Serial.print("\t\t");
    Serial.print(records[idx].std_speedup, 2); Serial.print("x\t\t");
    Serial.print(records[idx].newton_speedup, 2); Serial.print("x\t\t");
    Serial.println(records[idx].test_size);
  }
}

// Performance trend analysis
void analyzeTrends() {
  if (record_count < 5) {
    Serial.println("Need at least 5 records for trend analysis.");
    return;
  }
  
  Serial.println("\n=== PERFORMANCE TRENDS ===");
  
  int trend_count = min(10, record_count);
  float early_avg = 0, recent_avg = 0;
  
  for (int i = 0; i < trend_count/2; i++) {
    int idx = (record_count >= MAX_RECORDS) ? (record_index + i) % MAX_RECORDS : i;
    early_avg += records[idx].std_speedup;
  }
  early_avg /= (trend_count/2);
  
  int recent_start = record_count - trend_count/2;
  for (int i = recent_start; i < record_count; i++) {
    int idx = (record_count >= MAX_RECORDS) ? (record_index + i) % MAX_RECORDS : i;
    recent_avg += records[idx].std_speedup;
  }
  recent_avg /= (trend_count/2);
  
  float trend = recent_avg - early_avg;
  Serial.print("Fast InvSqrt Speedup Trend: ");
  if (trend > 0.1) {
    Serial.print("+"); Serial.print(trend, 2); Serial.println("x (Improving)");
  } else if (trend < -0.1) {
    Serial.print(trend, 2); Serial.println("x (Degrading)");
  } else {
    Serial.println("Stable");
  }
  
  unsigned long uptime = millis();
  Serial.print("System Uptime: "); Serial.print(uptime/1000); Serial.println(" seconds");
  if (uptime > 300000) { 
    Serial.println("Note: Long uptime may affect performance due to thermal effects");
  }
}

unsigned long runBenchmark(int test_size) {
  unsigned long std_time, fast_time, newton_time;
  volatile float sum = 0; 
  
  Serial.print("Running benchmark with "); Serial.print(test_size); Serial.println(" iterations...");
  
  //standardInvSqrt time
  sum = 0;
  unsigned long start = micros();
  for (int i = 0; i < test_size; i++) {
    float x = (i + 1) * 0.001f;
    float val = hw_inv_sqrt(x);
    sum += val;
  }
  std_time = micros() - start;
  
  //QuakeFastInvSqrt time
  sum = 0;
  start = micros();
  for (int i = 0; i < test_size; i++) {
    float x = (i + 1) * 0.001f;
    float val = fast_inv_sqrt(x);
    sum += val;
  }
  fast_time = micros() - start;
  
  //Newton-Raphson time
  sum = 0;
  start = micros();
  for (int i = 0; i < test_size; i++) {
    float x = (i + 1) * 0.001f;
    float val = newton_inv_sqrt(x);
    sum += val;
  }
  newton_time = micros() - start;
  //Results
  Serial.println("--- Benchmark Results ---");
  Serial.print("Standard: "); Serial.print(std_time); Serial.println(" μs");
  Serial.print("Fast:     "); Serial.print(fast_time); Serial.print(" μs (");
  Serial.print((float)std_time/fast_time, 2); Serial.println("x faster)");
  Serial.print("Newton:   "); Serial.print(newton_time); Serial.print(" μs (");
  Serial.print((float)std_time/newton_time, 2); Serial.println("x faster)");
  
  addRecord(std_time, fast_time, newton_time, test_size);
  
  return std_time + fast_time + newton_time;  // Total time
}

void setup() {
  Serial.begin(115200);
  while (!Serial) {
    break;
  }
  
  Serial.println("ESP32 Inverse Square Root Benchmark with Runtime Recording");
  Serial.println("==========================================================");
  
  int test_sizes[] = {10000, 25000, 50000};
  for (int i = 0; i < 3; i++) {
    runBenchmark(test_sizes[i]);
    Serial.println();
  }
  
  printRuntimeStatistics();
  
  Serial.println("\n=== INTERACTIVE COMMANDS ===");
  Serial.println("Send 's' for statistics");
  Serial.println("Send 'r' for detailed records");
  Serial.println("Send 't' for trend analysis");
  Serial.println("Send 'b' for new benchmark");
  Serial.println("Send 'c' to clear records");
  Serial.println("Send 'q' for quick test");
}

void loop() {
  // Handle serial commands
  if (Serial.available()) {
    char cmd = Serial.read();
    Serial.flush();  // Clear buffer
    
    switch (cmd) {
      case 's':
        printRuntimeStatistics();
        break;
        
      case 'r':
        printDetailedRecords();
        break;
        
      case 't':
        analyzeTrends();
        break;
        
      case 'b':
        runBenchmark(random(25000, 25000000));  // Standard benchmark
        Serial.println();
        break;
        
      case 'c':
        record_count = 0;
        record_index = 0;
        Serial.println("Records cleared.");
        break;
        
      case 'q':
        {
          float testVal = random(1, 10000) * 0.001f;
          
          unsigned long start = micros();
          volatile float std_result = hw_inv_sqrt(testVal);
          unsigned long std_time = micros() - start;
          
          start = micros();
          volatile float fast_result = fast_inv_sqrt(testVal);
          unsigned long fast_time = micros() - start;
          
          start = micros();
          volatile float newton_result = newton_inv_sqrt(testVal);
          unsigned long newton_time = micros() - start;
          
          Serial.println("--- Quick Test ---");
          Serial.print("Input: "); Serial.println(testVal, 4);
          Serial.print("Standard: "); Serial.print(std_result, 6); 
          Serial.print(" ("); Serial.print(std_time); Serial.println(" μs)");
          Serial.print("Fast:     "); Serial.print(fast_result, 6); 
          Serial.print(" ("); Serial.print(fast_time); Serial.println(" μs)");
          Serial.print("Newton:   "); Serial.print(newton_result, 6); 
          Serial.print(" ("); Serial.print(newton_time); Serial.println(" μs)");
        }
        break;
        
      default:
        Serial.println("Unknown command. Use s/r/t/b/c/q");
        break;
    }
    Serial.println();
  }
  
  // Auto-benchmark every 30 seconds
  // static unsigned long lastAutoBench = 0;
  // if (millis() - lastAutoBench > 30000) {
  //   lastAutoBench = millis();
  //   Serial.println("--- Auto Benchmark ---");
  //   runBenchmark(15000);
  //   Serial.println();
  // }
}