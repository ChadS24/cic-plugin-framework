/* Routes-mode context (CFW 0.8.6+). Each loader owns one persistent context.
 * magic lets the runtime reject the context of a pre-0.8.6 bootstrap (which
 * passes its CicFwLoader, first field = loader state 0..3). */
#define CF_ROUTE_MAGIC 0x43465254u /* "CFRT" */
typedef struct CfRoute {
    unsigned magic;
    void *app;
    const char *target; /* @settings = package management, else plugin ID or slot */
    unsigned caps;
} CfRoute;
