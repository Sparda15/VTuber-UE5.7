#pragma once

#include "CoreMinimal.h"
#pragma push_macro("check")

#include "Windows/AllowWindowsPlatformTypes.h"
#include "Windows/PreWindowsApi.h"

PRAGMA_PUSH_PLATFORM_DEFAULT_PACKING
THIRD_PARTY_INCLUDES_START

#ifdef check
#undef check
#endif
#ifdef INT
#undef INT
#endif
#ifdef FLOAT
#undef FLOAT
#endif
#ifdef DOUBLE
#undef DOUBLE
#endif
#ifdef BOOL
#undef BOOL
#endif
#ifdef BOOLEAN
#undef BOOLEAN
#endif
#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif

#include <opencv2/core.hpp>
#include <opencv2/core/ocl.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/videoio.hpp>
//#include <opencv2/highgui.hpp>
//#include <opencv2/dnn.hpp>
#include <opencv2/objdetect.hpp>

#ifdef check
#undef check
#endif

THIRD_PARTY_INCLUDES_END
PRAGMA_POP_PLATFORM_DEFAULT_PACKING

#include "Windows/PostWindowsApi.h"
#include "Windows/HideWindowsPlatformTypes.h"
#pragma pop_macro("check")
