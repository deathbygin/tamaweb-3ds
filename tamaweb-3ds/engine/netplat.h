// Services implemented per platform and exposed to JS on the __native object.
#pragma once
#include "core.h"
void platformBindings(JSContext* c, JSValue native);
void platformUnbind(JSContext* c);
