// Minimal OpenCL 1.2 ABI for x64. No SDK or link-time OpenCL dependency.
#include "gate.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
static HMODULE lib;
#define LOAD() LoadLibraryExW(L"OpenCL.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32)
#define SYM(n) GetProcAddress(lib, n)
#else
#include <dlfcn.h>
static void *lib;
#define LOAD() dlopen("libOpenCL.so.1", RTLD_NOW)
#define SYM(n) dlsym(lib, n)
#endif
#include "kernel_data.h"
typedef void *H;
typedef unsigned U;
typedef uint64_t L;
#define API(X)                                                                 \
  X(int, GetPlatformIDs, (U, H *, U *))                                        \
  X(int, GetDeviceIDs, (H, L, U, H *, U *)) X(                                 \
      int, GetDeviceInfo, (H, U, size_t, void *, size_t *))                    \
      X(H, CreateContext,                                                      \
        (const intptr_t *, U, const H *,                                       \
         void (*)(const char *, const void *, size_t, void *), void *, int *)) \
          X(H, CreateCommandQueue,                                             \
            (H, H, L, int *)) X(H, CreateProgramWithSource,                    \
                                (H, U, const char **, const size_t *, int *))  \
              X(int, BuildProgram,                                             \
                (H, U, const H *, const char *, void (*)(H, void *), void *))  \
                  X(int, GetProgramBuildInfo,                                  \
                    (H, H, U, size_t, void *, size_t *))                       \
                      X(H, CreateKernel, (H, const char *, int *))             \
                          X(H, CreateBuffer, (H, L, size_t, void *, int *)) X( \
                              int, SetKernelArg, (H, U, size_t, const void *)) \
                              X(int, EnqueueWriteBuffer,                       \
                                (H, H, U, size_t, size_t, const void *, U,     \
                                 const H *, H *)) X(int, EnqueueReadBuffer,    \
                                                    (H, H, U, size_t, size_t,  \
                                                     void *, U, const H *,     \
                                                     H *))                     \
                                  X(int, EnqueueNDRangeKernel,                 \
                                    (H, H, U, const size_t *, const size_t *,  \
                                     const size_t *, U, const H *, H *))       \
                                      X(int, ReleaseMemObject,                 \
                                        (H)) X(int, ReleaseKernel, (H))        \
                                          X(int, ReleaseProgram, (H))          \
                                              X(int, ReleaseCommandQueue, (H)) \
                                                  X(int, ReleaseContext, (H))
#define DECL(r, n, a) static r(*n) a;
API(DECL)
static H ctx, queue, prog, fun, dev, buf[5];
static int mode = -1, selected = 0;
static size_t capacity[5], maxAlloc;
static L memory, fp;
static char info[2048] = "CPU FP64";
const char *gate_info(void) { return info; }
void gate_close(void) {
  for (int i = 0; i < 5; i++) {
    if (buf[i])
      ReleaseMemObject(buf[i]);
    buf[i] = NULL;
    capacity[i] = 0;
  }
  if (fun)
    ReleaseKernel(fun);
  if (prog)
    ReleaseProgram(prog);
  if (queue)
    ReleaseCommandQueue(queue);
  if (ctx)
    ReleaseContext(ctx);
  fun = prog = queue = ctx = NULL;
  mode = -1;
}
#define CHECK(cmd)                                                             \
  do {                                                                         \
    int status = (cmd);                                                        \
    if (status) {                                                              \
      snprintf(info, sizeof info, "%s error %d", #cmd, status);                \
      gate_close();                                                            \
      return -20;                                                              \
    }                                                                          \
  } while (0)
int gate_device(int index) {
  gate_close();
  dev = NULL;
  if (!lib)
    lib = LOAD();
  if (!lib) {
    strcpy(info, "OpenCL loader fehlt");
    return -10;
  }
#ifdef _WIN32
#define RESOLVE(r, n, a)                                                       \
  {                                                                            \
    FARPROC fn = SYM("cl" #n);                                                 \
    if (!fn)                                                                   \
      return -11;                                                              \
    memcpy(&n, &fn, sizeof fn);                                                \
  }
#else
#define RESOLVE(r, n, a)                                                       \
  {                                                                            \
    void *fn = SYM("cl" #n);                                                   \
    if (!fn)                                                                   \
      return -11;                                                              \
    memcpy(&n, &fn, sizeof fn);                                                \
  }
#endif
  API(RESOLVE)
  H platforms[32], devices[64];
  U np = 0, nd = 0;
  CHECK(GetPlatformIDs(32, platforms, &np));
  int count = 0;
  for (U i = 0; i < np && i < 32 && !dev; i++) {
    int rc = GetDeviceIDs(platforms[i], 0xffffffffu, 64, devices, &nd);
    if (rc == -1)
      continue;
    CHECK(rc);
    for (U j = 0; j < nd && j < 64; j++)
      if (count++ == index) {
        dev = devices[j];
        break;
      }
  }
  if (!dev) {
    strcpy(info, "Kein solches OpenCL-Geraet");
    return -12;
  }
  selected = index;
  char name[256] = {0}, driver[256] = {0}, version[256] = {0};
  L type, localMem;
  size_t wg;
  U cu;
#define GET(key, var) CHECK(GetDeviceInfo(dev, key, sizeof(var), &var, NULL))
  GET(0x102B, name);
  GET(0x102D, driver);
  GET(0x102F, version);
  GET(0x1000, type);
  GET(0x1010, maxAlloc);
  GET(0x101f, memory);
  GET(0x1023, localMem);
  GET(0x1004, wg);
  GET(0x1002, cu);
  fp = 0;
  if (GetDeviceInfo(dev, 0x1032, sizeof fp, &fp, NULL))
    fp = 0;
  snprintf(
      info, sizeof info,
      "%d %s %s | %s %s | CU %u global %zu max %zu local %zu WG %zu FP64 %d",
      index, (type & 4) ? "GPU" : "CPU/other", name, version, driver, cu,
      (size_t)memory, maxAlloc, (size_t)localMem, wg, fp != 0);
  return 0;
}
static int start(int precision) {
  int e = gate_device(selected);
  if (e)
    return e;
  if (precision && !fp) {
    strcpy(info, "Kein FP64");
    return -13;
  }
  ctx = CreateContext(NULL, 1, &dev, NULL, NULL, &e);
  CHECK(e);
  queue = CreateCommandQueue(ctx, dev, 0, &e);
  CHECK(e);
  const char *text = (const char *)source;
  prog = CreateProgramWithSource(ctx, 1, &text, NULL, &e);
  CHECK(e);
  e = BuildProgram(prog, 1, &dev,
                   precision ? "-cl-std=CL1.2 -DFP64=1"
                             : "-cl-std=CL1.2 -DFP64=0",
                   NULL, NULL);
  if (e) {
    size_t len = 0;
    GetProgramBuildInfo(prog, dev, 0x1183, 0, NULL, &len);
    char *log = (char *)calloc(len + 1, 1);
    if (log) {
      GetProgramBuildInfo(prog, dev, 0x1183, len, log, NULL);
      fprintf(stderr, "%s\n", log);
      free(log);
    }
    CHECK(e);
  }
  fun = CreateKernel(prog, "evolve", &e);
  CHECK(e);
  mode = precision;
  return 0;
}
int dispatch(int n, int k, const int *ids, const double *par, const double *aux,
             const double *x, double *next, double total, int precision) {
  if (mode != precision) {
    int rc = start(precision);
    if (rc)
      return rc;
  }
  size_t len = (size_t)n * (8 + k), unit = precision ? 8 : 4, range = (size_t)n;
  size_t sizes[] = {ids ? (size_t)n * k * 4 : 0, G_COUNT * unit,
                    3 * range * unit, len * unit, len * unit};
  const void *input[] = {ids, par, aux, x, NULL};
  CHECK(SetKernelArg(fun, 0, sizeof n, &n));
  CHECK(SetKernelArg(fun, 1, sizeof k, &k));
  if (len * unit > memory / 4)
    return -14;
  for (U b = 0; b < 5; b++) {
    size_t bytes = sizes[b];
    if (bytes > maxAlloc)
      return -14;
    if (bytes > capacity[b]) {
      if (buf[b]) {
        CHECK(ReleaseMemObject(buf[b]));
        buf[b] = NULL;
      }
      int err;
      buf[b] = CreateBuffer(ctx, 1, bytes, NULL, &err);
      CHECK(err);
      capacity[b] = bytes;
    }
    H mem = bytes ? buf[b] : NULL;
    if (bytes && input[b]) {
      const void *data = input[b];
      float *tmp = NULL;
      if (!precision && b) {
        tmp = (float *)malloc(bytes);
        if (!tmp)
          return -15;
        for (size_t i = 0; i < bytes / 4; i++)
          tmp[i] = (float)((const double *)data)[i];
        data = tmp;
      }
      int rc = EnqueueWriteBuffer(queue, mem, 1, 0, bytes, data, 0, NULL, NULL);
      free(tmp);
      CHECK(rc);
    }
    CHECK(SetKernelArg(fun, b + 2, sizeof mem, &mem));
  }
  float sum = (float)total;
  CHECK(SetKernelArg(fun, 7, unit,
                     precision ? (const void *)&total : (const void *)&sum));
  CHECK(EnqueueNDRangeKernel(queue, fun, 1, NULL, &range, NULL, 0, NULL, NULL));
  if (precision) {
    CHECK(EnqueueReadBuffer(queue, buf[4], 1, 0, len * unit, next, 0, NULL,
                            NULL));
  } else {
    float *tmp = (float *)malloc(len * unit);
    if (!tmp)
      return -15;
    int rc =
        EnqueueReadBuffer(queue, buf[4], 1, 0, len * unit, tmp, 0, NULL, NULL);
    if (!rc)
      for (size_t i = 0; i < len; i++)
        next[i] = tmp[i];
    free(tmp);
    CHECK(rc);
  }
  return 0;
}
