#include <assert.h>
#include <bare.h>
#include <js.h>
#include <path.h>
#include <rlimit.h>
#include <signal.h>
#include <stdlib.h>
#include <string>
#include <uv.h>

#ifndef _WIN32
#include <unistd.h>
#endif

#include <QGuiApplication>
#include <QSocketNotifier>
#include <QTimer>

static uv_barrier_t bare__platform_ready;
static uv_async_t bare__platform_shutdown;
static uv_thread_t bare__platform_thread;
static js_platform_t *bare__platform;

static uv_loop_t *bare__loop;
static uv_async_t bare__shutdown;
static bare_t *bare;

static QSocketNotifier *bare__poll;
static QTimer *bare__timer;

static bool bare__exited;
static bool bare__running;

static void
bare__on_shutdown(uv_async_t *handle) {
  uv_close(reinterpret_cast<uv_handle_t *>(handle), nullptr);
}

static void
bare__on_platform_thread(void *data) {
  int err;

  uv_loop_t loop;
  err = uv_loop_init(&loop);
  assert(err == 0);

  err = uv_async_init(&loop, &bare__platform_shutdown, bare__on_shutdown);
  assert(err == 0);

  err = js_create_platform(&loop, nullptr, &bare__platform);
  assert(err == 0);

  uv_barrier_wait(&bare__platform_ready);

  err = uv_run(&loop, UV_RUN_DEFAULT);
  assert(err == 0);

  err = js_destroy_platform(bare__platform);
  assert(err == 0);

  err = uv_run(&loop, UV_RUN_DEFAULT);
  assert(err == 0);

  err = uv_loop_close(&loop);
  assert(err == 0);
}

static std::string
bare__resource(const char *name) {
  int err;

  size_t len;

  char bin[4096];
  len = sizeof(bin);

  err = uv_exepath(bin, &len);
  assert(err == 0);

  char resource[4096];
  len = sizeof(resource);

#if defined(Q_OS_MACOS)
  err = path_join(
    (const char *[]) {bin, "..", "..", "Resources", name, nullptr},
    resource,
    &len,
    path_behavior_system
  );
#elif defined(Q_OS_LINUX)
  size_t dir;
  err = path_dirname(bin, &dir, path_behavior_system);
  assert(err == 0);

  err = path_join(
    (const char *[]) {bin, "..", "..", "share", &bin[dir], name, nullptr},
    resource,
    &len,
    path_behavior_system
  );
#else
  err = path_join(
    (const char *[]) {bin, "..", name, nullptr},
    resource,
    &len,
    path_behavior_system
  );
#endif
  assert(err == 0);

  return std::string(resource, len);
}

static void
bare__run(void) {
  int err;

  if (bare__running) return;

  bare__running = true;

  err = bare_run(bare, UV_RUN_NOWAIT);
  assert(err >= 0);

  bare__running = false;

  if (bare__exited) return;

  int timeout = uv_backend_timeout(bare__loop);

  if (timeout < 0) bare__timer->stop();
  else bare__timer->start(timeout);
}

static void
bare__launch(void) {
  int err;

  err = bare_load(bare, bare__resource("app.bundle").c_str(), nullptr, nullptr);
  (void) err;

  bare__poll = new QSocketNotifier(uv_backend_fd(bare__loop), QSocketNotifier::Read);

  QObject::connect(bare__poll, &QSocketNotifier::activated, bare__run);

  bare__timer = new QTimer();

  bare__timer->setSingleShot(true);
  bare__timer->setTimerType(Qt::PreciseTimer);

  QObject::connect(bare__timer, &QTimer::timeout, bare__run);

  bare__run();
}

static int
bare__terminate(void) {
  int err;

  delete bare__poll;
  delete bare__timer;

  err = uv_async_send(&bare__shutdown);
  assert(err == 0);

  if (!bare__exited) {
    err = bare_terminate(bare);
    assert(err == 0);

    err = bare_run(bare, UV_RUN_DEFAULT);
    assert(err == 0);
  }

  int exit_code;
  err = bare_teardown(bare, UV_RUN_DEFAULT, &exit_code);
  assert(err == 0);

  err = uv_loop_close(bare__loop);
  assert(err == 0);

  err = uv_async_send(&bare__platform_shutdown);
  assert(err == 0);

  uv_thread_join(&bare__platform_thread);

  return exit_code;
}

static void
bare__on_exit(bare_t *bare, void *data) {
  bare__exited = true;

  QCoreApplication::quit();
}

int
main(int argc, char *argv[]) {
  int err;

#ifdef SIGPIPE
  signal(SIGPIPE, SIG_IGN);
#endif

  err = rlimit_set(rlimit_open_files, rlimit_infer);
  assert(err == 0);

  uv_disable_stdio_inheritance();

  argv = uv_setup_args(argc, argv);

  err = uv_barrier_init(&bare__platform_ready, 2);
  assert(err == 0);

  err = uv_thread_create(&bare__platform_thread, bare__on_platform_thread, nullptr);
  assert(err == 0);

  uv_barrier_wait(&bare__platform_ready);

  uv_barrier_destroy(&bare__platform_ready);

  bare__loop = uv_default_loop();

  auto preflight = bare__resource("preflight.bundle");

  uv_fs_t fs;
  err = uv_fs_access(bare__loop, &fs, preflight.c_str(), R_OK, nullptr);

  if (err == 0) {
    err = bare_setup(bare__loop, bare__platform, nullptr, argc, const_cast<const char **>(argv), nullptr, &bare);
    assert(err == 0);

    err = bare_load(bare, preflight.c_str(), nullptr, nullptr);
    (void) err;

    err = bare_run(bare, UV_RUN_DEFAULT);
    assert(err == 0);

    int exit_code;
    err = bare_teardown(bare, UV_RUN_DEFAULT, &exit_code);
    assert(err == 0);

    if (exit_code != 0) _Exit(exit_code);
  }

  err = uv_async_init(bare__loop, &bare__shutdown, bare__on_shutdown);
  assert(err == 0);

  err = bare_setup(bare__loop, bare__platform, nullptr, argc, const_cast<const char **>(argv), nullptr, &bare);
  assert(err == 0);

  err = bare_on_exit(bare, bare__on_exit, nullptr);
  assert(err == 0);

  QGuiApplication app(argc, argv);

  QTimer::singleShot(0, bare__launch);

  app.exec();

  return bare__terminate();
}
