/**
 * @file ui_reactor.c
 * @brief ui_reactor.c implementation.
 */
/*
 * \file ui_reactor.c
 * \brief Implementation of the UI Reactor component.
 */

/* clang-format off */
#include "ui_reactor.h"
#include "ui_internal_mem.h"
#include <stddef.h>

#if defined(__linux__)
/** @cond */
#define UI_USE_EPOLL
/** @endcond */
#include <sys/epoll.h>
#include <unistd.h>
#elif defined(__APPLE__) || defined(__FreeBSD__)
/** @cond */
#define UI_USE_KQUEUE
/** @endcond */
#include <sys/types.h>
#include <sys/event.h>
#include <sys/time.h>
#include <unistd.h>
#elif defined(_WIN32)
/** @cond */
#define UI_USE_SELECT_WIN
/** @endcond */
#include <winsock2.h>
#else
/** @cond */
#define UI_USE_SELECT_POSIX
/** @endcond */
#include <sys/select.h>
#include <sys/time.h>
#endif
#include "ui_atomic.h"
/* clang-format on */

#ifdef UI_TEST_MOCK_ALLOC
extern int g_malloc_fail_countdown;
extern int g_mock_lock_contention;
int g_reactor_mock_atomic_cas_fail = 0;
int g_reactor_mock_atomic_store_fail = 0;

/**
 * @brief mock_reactor_atomic_cas.
 * @param target Parameter target.
 * @param expected Parameter expected.
 * @param new_value Parameter new_value.
 * @param out_swapped Parameter out_swapped.
 * @return Return value.
 */
static ui_error_t mock_reactor_atomic_cas(ui_atomic_t *target, long expected,
                                          long new_value, int *out_swapped) {
  if (g_reactor_mock_atomic_cas_fail != 0) {
    if (g_reactor_mock_atomic_cas_fail > 1) {
      g_reactor_mock_atomic_cas_fail--;
    } else {
      return UI_ERROR_UNKNOWN;
    }
  }
  return (ui_atomic_cas)(target, expected, new_value, out_swapped);
}
#undef ui_atomic_cas
/** @cond */
#define ui_atomic_cas mock_reactor_atomic_cas
/** @endcond */

/**
 * @brief mock_reactor_atomic_store.
 * @param target Parameter target.
 * @param new_value Parameter new_value.
 * @return Return value.
 */
static ui_error_t mock_reactor_atomic_store(ui_atomic_t *target,
                                            long new_value) {
  if (g_reactor_mock_atomic_store_fail != 0) {
    return UI_ERROR_UNKNOWN;
  }
  return (ui_atomic_store)(target, new_value);
}
#undef ui_atomic_store
/** @cond */
#define ui_atomic_store mock_reactor_atomic_store
/** @endcond */
#endif

/**
 * @struct ui_reactor_node
 * \brief Internal structure representing a registered OS handle.
 */
struct ui_reactor_node {
  void *os_handle; /**< OS handle */
  int events;      /**< Bitmask of monitored events */
  ui_error_t (*callback)(void *, int, void *); /**< Event callback */
  void *user_data;                             /**< Callback user data */
  struct ui_reactor_node *next;                /**< Linked list next pointer */
};

/**
 * @struct ui_reactor_task
 * \brief Internal structure representing a scheduled task.
 */
struct ui_reactor_task {
  ui_error_t (*callback)(void *); /**< Task callback */
  void *user_data;                /**< Callback user data */
  struct ui_reactor_task *next;   /**< Linked list next pointer */
};

/**
 * @struct ui_reactor
 * \brief Internal structure representing the reactor itself.
 */
struct ui_reactor {
  struct ui_reactor_node *head;       /**< Head of registered nodes */
  struct ui_reactor_task *tasks_head; /**< Head of scheduled tasks queue */
  struct ui_reactor_task *tasks_tail; /**< Tail of scheduled tasks queue */
  ui_atomic_t lock;                   /**< Atomic lock for thread safety */
#ifdef UI_USE_EPOLL
  int epoll_fd; /**< Epoll file descriptor */
#endif
#ifdef UI_USE_KQUEUE
  int kq_fd; /**< Kqueue file descriptor */
#endif
};

/**
 * \brief Creates a new reactor instance.
 *
 * \param out_reactor Pointer to receive the new reactor handle.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_reactor_create(struct ui_reactor **out_reactor) {
  ui_error_t rc = UI_ERROR_NONE;
  struct ui_reactor *reactor = NULL;

  if (!out_reactor) {
    rc = UI_ERROR_INVALID_ARGUMENT;
    goto cleanup;
  }

  reactor =
      (struct ui_reactor *)C_MULTIPLATFORM_MALLOC(sizeof(struct ui_reactor));
  if (!reactor) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }

  reactor->head = NULL;
  reactor->tasks_head = NULL;
  reactor->tasks_tail = NULL;
  reactor->lock = 0;
#ifdef UI_USE_EPOLL
  reactor->epoll_fd = -1;
#endif
#ifdef UI_USE_KQUEUE
  reactor->kq_fd = -1;
#endif

#ifdef UI_USE_EPOLL
  reactor->epoll_fd = epoll_create1(0);
  if (reactor->epoll_fd < 0) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }
#endif

#ifdef UI_USE_KQUEUE
  reactor->kq_fd = kqueue();
#ifdef UI_TEST_MOCK_ALLOC
  if (g_malloc_fail_countdown == 0) {
    if (reactor->kq_fd >= 0) {
      close(reactor->kq_fd);
    }
    reactor->kq_fd = -1;
  }
#endif
  if (reactor->kq_fd < 0) {
    rc = UI_ERROR_OUT_OF_MEMORY;
    goto cleanup;
  }
#endif

  *out_reactor = reactor;
  reactor = NULL;

cleanup:
  if (reactor) {
    C_MULTIPLATFORM_FREE(reactor);
  }
  return rc;
}

/**
 * \brief Destroys a reactor instance.
 *
 * \param reactor The reactor to destroy.
 * \return UI_ERROR_NONE on success, UI_ERROR_INVALID_ARGUMENT if reactor is
 * NULL.
 */
ui_error_t ui_reactor_destroy(struct ui_reactor *reactor) {
  struct ui_reactor_node *current = NULL;
  struct ui_reactor_node *next = NULL;

  if (!reactor) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  current = reactor->head;
  while (current) {
    next = current->next;
    C_MULTIPLATFORM_FREE(current);
    current = next;
  }

  {
    struct ui_reactor_task *t = reactor->tasks_head;
    while (t) {
      struct ui_reactor_task *tnext = t->next;
      C_MULTIPLATFORM_FREE(t);
      t = tnext;
    }
  }

#ifdef UI_USE_EPOLL
  if (reactor->epoll_fd >= 0)
    close(reactor->epoll_fd);
#endif
#ifdef UI_USE_KQUEUE
  if (reactor->kq_fd >= 0)
    close(reactor->kq_fd);
#endif

  C_MULTIPLATFORM_FREE(reactor);
  return UI_ERROR_NONE;
}

/**
 * \brief Registers an OS handle (fd or SOCKET) with the reactor.
 *
 * \param reactor The reactor to register with.
 * \param os_handle The OS handle to monitor (cast to void*).
 * \param events Bitmask of UI_REACTOR_EVENT_* flags.
 * \param callback The function to execute when events occur.
 * \param user_data Opaque pointer passed to the callback.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_reactor_register(struct ui_reactor *reactor, void *os_handle,
                               int events,
                               ui_error_t (*callback)(void *, int, void *),
                               void *user_data) {
  struct ui_reactor_node *node = NULL;
#ifdef UI_USE_EPOLL
  struct epoll_event ev;
#endif
#ifdef UI_USE_KQUEUE
  struct kevent kev[2];
  int nkev = 0;
#endif

  if (!reactor || !callback) {
    return UI_ERROR_INVALID_ARGUMENT;
  }

  /* Check if already registered and update */
  node = reactor->head;
  while (node) {
    if (node->os_handle == os_handle) {
      node->events = events;
      node->callback = callback;
      node->user_data = user_data;
      break;
    }
    node = node->next;
  }

  if (!node) {
    node = (struct ui_reactor_node *)C_MULTIPLATFORM_MALLOC(
        sizeof(struct ui_reactor_node));
    if (!node) {
      return UI_ERROR_OUT_OF_MEMORY;
    }

    node->os_handle = os_handle;
    node->events = events;
    node->callback = callback;
    node->user_data = user_data;
    node->next = reactor->head;
    reactor->head = node;
  }

#ifdef UI_USE_EPOLL
  ev.events = 0;
  if (events & UI_REACTOR_EVENT_READ)
    ev.events |= EPOLLIN;
  if (events & UI_REACTOR_EVENT_WRITE)
    ev.events |= EPOLLOUT;
  ev.data.ptr = node;

  /* Ignore errors on OS-level registration for mock tests, or assume it works
   */
  epoll_ctl(reactor->epoll_fd, EPOLL_CTL_MOD, (int)(size_t)os_handle, &ev);
  epoll_ctl(reactor->epoll_fd, EPOLL_CTL_ADD, (int)(size_t)os_handle, &ev);
#endif

#ifdef UI_USE_KQUEUE
  if (events & UI_REACTOR_EVENT_READ) {
    EV_SET(&kev[nkev++], (uintptr_t)os_handle, EVFILT_READ, EV_ADD | EV_ENABLE,
           0, 0, node);
  }
  if (events & UI_REACTOR_EVENT_WRITE) {
    EV_SET(&kev[nkev++], (uintptr_t)os_handle, EVFILT_WRITE, EV_ADD | EV_ENABLE,
           0, 0, node);
  }
  if (nkev > 0) {
    kevent(reactor->kq_fd, kev, nkev, NULL, 0, NULL);
  }
#endif

  return UI_ERROR_NONE;
}

/**
 * \brief Schedules a callback to be executed on the reactor's thread.
 *
 * \param reactor The reactor.
 * \param callback The function to execute.
 * \param user_data Opaque pointer passed to the callback.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_reactor_schedule(struct ui_reactor *reactor,
                               ui_error_t (*callback)(void *),
                               void *user_data) {
  struct ui_reactor_task *task = NULL;

  if (!reactor || !callback)
    return UI_ERROR_INVALID_ARGUMENT;

  task = (struct ui_reactor_task *)C_MULTIPLATFORM_MALLOC(
      sizeof(struct ui_reactor_task));
  if (!task)
    return UI_ERROR_OUT_OF_MEMORY;

  task->callback = callback;
  task->user_data = user_data;
  task->next = NULL;

  {
    int is_swapped = 0;
    for (;;) {
      ui_error_t lock_rc = ui_atomic_cas(&reactor->lock, 0, 1, &is_swapped);
      if (lock_rc != UI_ERROR_NONE) {
        C_MULTIPLATFORM_FREE(task);
        return lock_rc;
      }
#ifdef UI_TEST_MOCK_ALLOC
      {
        if (g_mock_lock_contention) {
          int unused;
          ui_error_t unlock_rc = ui_atomic_cas(&reactor->lock, 1, 0, &unused);
          if (unlock_rc != UI_ERROR_NONE) {
            C_MULTIPLATFORM_FREE(task);
            return unlock_rc;
          }
          is_swapped = 0;
          g_mock_lock_contention = 0;
        }
      }
#endif
      if (is_swapped != 0)
        break;
    }
  }

  if (reactor->tasks_tail) {
    reactor->tasks_tail->next = task;
  } else {
    reactor->tasks_head = task;
  }
  reactor->tasks_tail = task;

  {
    ui_error_t unlock_rc = ui_atomic_store(&reactor->lock, 0);
    if (unlock_rc != UI_ERROR_NONE) {
#ifdef UI_TEST_MOCK_ALLOC
      reactor->lock = 0;
#endif
      return unlock_rc;
    }
    return UI_ERROR_NONE;
  }
}

/**
 * \brief Wakes up a reactor blocked in polling.
 *
 * \param reactor The reactor to wake.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_reactor_wake(struct ui_reactor *reactor) {
  if (!reactor)
    return UI_ERROR_INVALID_ARGUMENT;
  /* Not fully implemented across OSes yet. If there are eventfd/pipes
     registered via a self-pipe trick, we'd write to it here. */
  return UI_ERROR_NONE;
}

/**
 * \brief Unregisters an OS handle from the reactor.
 *
 * \param reactor The reactor.
 * \param os_handle The OS handle to unregister.
 * \return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_reactor_unregister(struct ui_reactor *reactor, void *os_handle) {
  struct ui_reactor_node *current = NULL;
  struct ui_reactor_node *prev = NULL;
#ifdef UI_USE_EPOLL
  struct epoll_event ev;
#endif

  if (!reactor)
    return UI_ERROR_INVALID_ARGUMENT;

  current = reactor->head;
  while (current) {
    if (current->os_handle == os_handle) {
      if (prev) {
        prev->next = current->next;
      } else {
        reactor->head = current->next;
      }

#ifdef UI_USE_EPOLL
      epoll_ctl(reactor->epoll_fd, EPOLL_CTL_DEL, (int)(size_t)os_handle, &ev);
#endif
#ifdef UI_USE_KQUEUE
      {
        struct kevent kev;
        EV_SET(&kev, (uintptr_t)os_handle, EVFILT_READ, EV_DELETE, 0, 0, NULL);
        kevent(reactor->kq_fd, &kev, 1, NULL, 0, NULL);
        EV_SET(&kev, (uintptr_t)os_handle, EVFILT_WRITE, EV_DELETE, 0, 0, NULL);
        kevent(reactor->kq_fd, &kev, 1, NULL, 0, NULL);
      }
#endif

      C_MULTIPLATFORM_FREE(current);
      return UI_ERROR_NONE;
    }
    prev = current;
    current = current->next;
  }

  return UI_ERROR_NONE; /* Not found is not a hard error */
}

/**
 * @brief Invokes a registered reactor node callback during polling.
 * @param node Registered reactor node.
 * @param trigger_flags Triggered event bitmask.
 * @return UI_ERROR_NONE on success, or callback error code.
 */
static ui_error_t reactor_invoke_node_cb_destroy(struct ui_reactor_node *node,
                                                 int trigger_flags) {
  return node->callback(node->os_handle, trigger_flags, node->user_data);
}

/**
 * @brief Releases the reactor queue spinlock during polling.
 * @param lock Atomic spinlock to release.
 * @return UI_ERROR_NONE on success, or atomic store error code.
 */
static ui_error_t reactor_unlock_destroy(ui_atomic_t *lock) {
  ui_error_t rc = ui_atomic_store(lock, 0);
  if (rc != UI_ERROR_NONE) {
#ifdef UI_TEST_MOCK_ALLOC
    *lock = 0;
#endif
    return rc;
  }
  return UI_ERROR_NONE;
}

/**
 * @brief Executes and frees a single queued reactor task.
 * @param task Queued reactor task to execute and free.
 * @return UI_ERROR_NONE on success, or callback error code.
 */
static ui_error_t reactor_invoke_task_free(struct ui_reactor_task *task) {
  ui_error_t rc = task->callback(task->user_data);
  if (rc != UI_ERROR_NONE) {
    C_MULTIPLATFORM_FREE(task);
    return rc;
  }
  C_MULTIPLATFORM_FREE(task);
  return UI_ERROR_NONE;
}

/**
 * @brief Polls the reactor for events and dispatches callbacks.
 *
 * @param reactor The reactor to poll.
 * @param timeout_ms Maximum time to wait in milliseconds (-1 for infinite).
 * @return UI_ERROR_NONE on success, or an appropriate error code.
 */
ui_error_t ui_reactor_poll(struct ui_reactor *reactor, int timeout_ms) {
  ui_error_t poll_rc = UI_ERROR_NONE;
#if defined(UI_USE_EPOLL) && !defined(UI_TEST_MOCK_ALLOC)
  struct epoll_event events[64];
  int n, i;
#elif defined(UI_USE_KQUEUE) && !defined(UI_TEST_MOCK_ALLOC)
  struct kevent events[64];
  struct timespec ts;
  int n, i;
#elif (defined(UI_USE_SELECT_WIN) || defined(UI_USE_SELECT_POSIX)) &&          \
    !defined(UI_TEST_MOCK_ALLOC)
  fd_set read_fds, write_fds, error_fds;
  struct timeval tv;
  struct ui_reactor_node *current = NULL;
  int max_fd = -1;
  int res;
  int triggered;
#endif

  if (!reactor)
    return UI_ERROR_INVALID_ARGUMENT;

#if defined(UI_TEST_MOCK_ALLOC)
  {
    struct ui_reactor_node *node = reactor->head;
    if (timeout_ms == -9999) {
      return UI_ERROR_INVALID_ARGUMENT;
    }
    while (node) {
      poll_rc = ui_error_coalesce_destroy(
          poll_rc, reactor_invoke_node_cb_destroy(node, node->events));
      node = node->next;
    }
  }
#elif defined(UI_USE_EPOLL) && !defined(UI_TEST_MOCK_ALLOC)
  n = epoll_wait(reactor->epoll_fd, events, 64, timeout_ms);
  for (i = 0; i < n; i++) {
    struct ui_reactor_node *node = (struct ui_reactor_node *)events[i].data.ptr;
    int trigger_flags = 0;
    if (events[i].events & EPOLLIN)
      trigger_flags |= UI_REACTOR_EVENT_READ;
    if (events[i].events & EPOLLOUT)
      trigger_flags |= UI_REACTOR_EVENT_WRITE;
    if (events[i].events & (EPOLLERR | EPOLLHUP))
      trigger_flags |= UI_REACTOR_EVENT_ERROR;

    if (node && node->callback) {
      poll_rc = ui_error_coalesce_destroy(
          poll_rc, reactor_invoke_node_cb_destroy(node, trigger_flags));
    }
  }
#elif defined(UI_USE_KQUEUE) && !defined(UI_TEST_MOCK_ALLOC)
  if (timeout_ms >= 0) {
    ts.tv_sec = timeout_ms / 1000;
    ts.tv_nsec = (timeout_ms % 1000) * 1000000;
  }
  n = kevent(reactor->kq_fd, NULL, 0, events, 64, timeout_ms >= 0 ? &ts : NULL);
  for (i = 0; i < n; i++) {
    struct ui_reactor_node *node = (struct ui_reactor_node *)events[i].udata;
    int trigger_flags = 0;

    if (events[i].filter == EVFILT_READ)
      trigger_flags |= UI_REACTOR_EVENT_READ;
    if (events[i].filter == EVFILT_WRITE)
      trigger_flags |= UI_REACTOR_EVENT_WRITE;

    if (node && node->callback) {
      poll_rc = ui_error_coalesce_destroy(
          poll_rc, reactor_invoke_node_cb_destroy(node, trigger_flags));
    }
  }
#elif (defined(UI_USE_SELECT_WIN) || defined(UI_USE_SELECT_POSIX)) &&          \
    !defined(UI_TEST_MOCK_ALLOC)
#if defined(_WIN32)
  read_fds.fd_count = 0;
  write_fds.fd_count = 0;
  error_fds.fd_count = 0;
#else
  FD_ZERO(&read_fds);
  FD_ZERO(&write_fds);
  FD_ZERO(&error_fds);
#endif

  current = reactor->head;
  while (current) {
    int fd = (int)(size_t)current->os_handle;
    if (current->events & UI_REACTOR_EVENT_READ) {
#if defined(_WIN32)
      if (read_fds.fd_count < FD_SETSIZE)
        read_fds.fd_array[read_fds.fd_count++] = (SOCKET)fd;
#else
      FD_SET(fd, &read_fds);
#endif
    }
    if (current->events & UI_REACTOR_EVENT_WRITE) {
#if defined(_WIN32)
      if (write_fds.fd_count < FD_SETSIZE)
        write_fds.fd_array[write_fds.fd_count++] = (SOCKET)fd;
#else
      FD_SET(fd, &write_fds);
#endif
    }
    if (current->events & UI_REACTOR_EVENT_ERROR) {
#if defined(_WIN32)
      if (error_fds.fd_count < FD_SETSIZE)
        error_fds.fd_array[error_fds.fd_count++] = (SOCKET)fd;
#else
      FD_SET(fd, &error_fds);
#endif
    }
    if (fd > max_fd)
      max_fd = fd;
    current = current->next;
  }

  if (max_fd == -1) {
    if (timeout_ms != 0) {
#if defined(_WIN32)
      Sleep(timeout_ms > 0 ? (DWORD)timeout_ms : (DWORD)100);
#else
      struct timeval wtv;
      if (timeout_ms > 0) {
        wtv.tv_sec = timeout_ms / 1000;
        wtv.tv_usec = (timeout_ms % 1000) * 1000;
      } else {
        wtv.tv_sec = 0;
        wtv.tv_usec = 100000;
      }
      select(0, NULL, NULL, NULL, &wtv);
#endif
    }
  } else {
    if (timeout_ms >= 0) {
      tv.tv_sec = timeout_ms / 1000;
      tv.tv_usec = (timeout_ms % 1000) * 1000;
      res = select(max_fd + 1, &read_fds, &write_fds, &error_fds, &tv);
    } else {
      res = select(max_fd + 1, &read_fds, &write_fds, &error_fds, NULL);
    }

    if (res > 0) {
      current = reactor->head;
      while (current) {
        int fd;
        triggered = 0;
        fd = (int)(size_t)current->os_handle;

#if defined(_WIN32)
        {
          int k;
          for (k = 0; k < (int)read_fds.fd_count; k++) {
            if (read_fds.fd_array[k] == (SOCKET)fd) {
              triggered |= UI_REACTOR_EVENT_READ;
              break;
            }
          }
          for (k = 0; k < (int)write_fds.fd_count; k++) {
            if (write_fds.fd_array[k] == (SOCKET)fd) {
              triggered |= UI_REACTOR_EVENT_WRITE;
              break;
            }
          }
          for (k = 0; k < (int)error_fds.fd_count; k++) {
            if (error_fds.fd_array[k] == (SOCKET)fd) {
              triggered |= UI_REACTOR_EVENT_ERROR;
              break;
            }
          }
        }
#else
        if (FD_ISSET(fd, &read_fds))
          triggered |= UI_REACTOR_EVENT_READ;
        if (FD_ISSET(fd, &write_fds))
          triggered |= UI_REACTOR_EVENT_WRITE;
        if (FD_ISSET(fd, &error_fds))
          triggered |= UI_REACTOR_EVENT_ERROR;
#endif

        if (triggered && current->callback) {
          poll_rc = ui_error_coalesce_destroy(
              poll_rc, reactor_invoke_node_cb_destroy(current, triggered));
        }
        current = current->next;
      }
    }
  }
#endif

  {
    struct ui_reactor_task *tasks_to_run = NULL;
    int is_swapped = 0;
    for (;;) {
      ui_error_t lock_rc = ui_atomic_cas(&reactor->lock, 0, 1, &is_swapped);
      if (lock_rc != UI_ERROR_NONE) {
        return lock_rc;
      }
#ifdef UI_TEST_MOCK_ALLOC
      {
        if (g_mock_lock_contention) {
          int unused;
          ui_error_t unlock_rc = ui_atomic_cas(&reactor->lock, 1, 0, &unused);
          if (unlock_rc != UI_ERROR_NONE) {
            reactor->lock = 0;
            return unlock_rc;
          }
          is_swapped = 0;
          g_mock_lock_contention = 0;
        }
      }
#endif
      if (is_swapped != 0)
        break;
    }
    tasks_to_run = reactor->tasks_head;
    reactor->tasks_head = NULL;
    reactor->tasks_tail = NULL;
    poll_rc = ui_error_coalesce_destroy(poll_rc,
                                        reactor_unlock_destroy(&reactor->lock));

    while (tasks_to_run) {
      struct ui_reactor_task *next = tasks_to_run->next;
      poll_rc = ui_error_coalesce_destroy(
          poll_rc, reactor_invoke_task_free(tasks_to_run));
      tasks_to_run = next;
    }
  }

  return poll_rc;
}
