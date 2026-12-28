#ifndef DRIVER_INIT_H
#define DRIVER_INIT_H

#include <zephyr/sys/iterable_sections.h>

struct leguily_driver {
    const char *name;
    int (*init)(void);
    int (*self_test)(void); // NULL si absent
};

#define LEGUILY_DRIVER_DEFINE(_name, _init, _self_test) \
    const STRUCT_SECTION_ITERABLE(leguily_driver, driver_##_name) = { \
        .name = #_name, .init = _init, .self_test = _self_test}

#endif /* DRIVER_INIT_H */