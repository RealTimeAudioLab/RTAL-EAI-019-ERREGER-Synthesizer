// SPDX-License-Identifier: GPL-3.0-only
#include "rtal_cpu2.h"
#include "synth.h"
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#include <atomic>
#include <cstdlib>
#include <esp_timer.h>
static TaskHandle_t worker = nullptr, owner = nullptr;
static SemaphoreHandle_t request = nullptr, done = nullptr;
static void (*job_fn)(uint32_t) = nullptr;
static uint32_t job_arg = 0;
static bool pending = false;
static int64_t submitted = 0;
static std::atomic<uint32_t> late_count{0}, jobs{0};
static void worker_task(void *) {
  for (;;) {
    if (xSemaphoreTake(request, portMAX_DELAY) != pdTRUE) continue;
    job_fn(job_arg);
    jobs.fetch_add(1, std::memory_order_relaxed);
    if (xSemaphoreGive(done) != pdTRUE) abort();
  }
}
int rtal_cpu2_init(void) {
  if (worker) return xTaskGetCurrentTaskHandle() == owner;
  owner = xTaskGetCurrentTaskHandle();
  request = xSemaphoreCreateBinary();
  done = xSemaphoreCreateBinary();
  if (request && done && xTaskCreatePinnedToCore(worker_task, "erreger_cpu2", 8192, nullptr,
      configMAX_PRIORITIES - 4, &worker, 0) == pdPASS) return 1;
  if (request) vSemaphoreDelete(request);
  if (done) vSemaphoreDelete(done);
  request = done = nullptr; worker = owner = nullptr;
  return 0;
}
int rtal_cpu2_run(void (*fn)(uint32_t), uint32_t arg) {
  if (!worker || !fn || pending || xTaskGetCurrentTaskHandle() != owner) return 0;
  job_fn = fn; job_arg = arg; pending = true;
  submitted = esp_timer_get_time();
  if (xSemaphoreGive(request) != pdTRUE) abort();
  return 1;
}
int rtal_cpu2_wait(void) {
  // Never allow the engine to repeat an in-flight job locally.
  if (!worker || !pending || xTaskGetCurrentTaskHandle() != owner) abort();
  while (xSemaphoreTake(done, portMAX_DELAY) != pdTRUE) {}
  if (esp_timer_get_time() - submitted > RTAL_BLOCK_US) late_count.fetch_add(1, std::memory_order_relaxed);
  pending = false;
  return 0;
}
uint32_t rtal_cpu2_overruns(void) { return late_count.load(std::memory_order_relaxed); }
uint32_t rtal_cpu2_jobs(void) { return jobs.load(std::memory_order_relaxed); }
