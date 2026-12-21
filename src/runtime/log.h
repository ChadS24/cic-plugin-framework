#ifndef CF_RUNTIME_LOG_H
#define CF_RUNTIME_LOG_H

/* A NULL id addresses the framework's own log. */
int cf_log_start(void);
int cf_log_set(int enabled);
void cf_log(const char *id, const char *event, const char *detail);
int cf_log_spawn(const char *id, const char *path, char *const argv[]);
int cf_log_paths(const char *id, char *directory, unsigned directory_size,
                 char *file, unsigned file_size);

#endif
