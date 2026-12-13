/* Private to routes.zip. Each loader owns one persistent context. */
typedef struct CfRoute {
    void *app;
    const char *target; /* @settings = package management, else plugin ID */
    unsigned caps;
} CfRoute;
