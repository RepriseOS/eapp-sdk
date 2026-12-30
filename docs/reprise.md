# RepriseOS-only apps

An app built with this SDK uses Apple's own eApp host. Every call in `eapp.h` and the other `eapp_*.h` headers works there. `eapp_reprise.h` holds the calls that need RepriseOS. The Homebrew extension provides them.

An app that uses one of these calls runs only on RepriseOS. Its Makefile says so:

```make
REPRISE_ONLY := yes
```

```c
#include "eapp_reprise.h"
```

Without `REPRISE_ONLY`, the header stops the build with "these calls run only on RepriseOS".

## What marks the app

| Where | What it says |
|---|---|
| The image | The text `RUNS ONLY ON REPRISEOS` after the header, and the version of the calls the app needs |
| `Manifest.plist` | `RequiresRepriseOS` with the same version |
| The end of the build | "RepriseOS only: this app does not start on Apple's own eApp host." |

`eapp-pack` compares the image with the package. It stops when only one of them is flagged. A packaging script that calls `eapp-pack` passes `--reprise-only`. One that imports `eapp_package.py` passes `reprise_only=True` to `package`.

An app without the flag is unchanged.

## What the user sees

The runtime checks for the calls before the app's `init`. When something is missing, the app shows one of these messages and ends with any button:

| Where the app starts | Message |
|---|---|
| Without RepriseOS | "This app runs only on RepriseOS." |
| With an older Homebrew extension | "Update the Homebrew extension to open this app." |

An app that starts has every call of the version it was built for. It needs no check of its own.

## Calls

| Call | Version | |
|---|---|---|
| `eapp_reprise_version` | 1 | The version of the calls Homebrew offers |

`examples/reprise` uses it.

## Adding a call

`eapp_reprise_abi.h` describes what Homebrew hands to the app. The extension includes the same file.

1. Add the function's pointer at the end of `struct eapp_reprise_host` and raise `EAPP_REPRISE_VERSION`. Existing members stay as they are.
2. Declare the call in `eapp_reprise.h` and forward it in `runtime/reprise.c`.
3. Add it to the table above.
4. Fill the pointer in the Homebrew extension. Release the extension before an app that needs it.

## Optional profiling on the stock host

Include `eapp_profile.h` to mark work for Developer Tools. Profiling needs no
`REPRISE_ONLY` setting. An app using only stock calls and profiling keeps its
usual entry points and imports. The stock host leaves the profile callback
empty. Calls return immediately when there is no callback. An app that never
references the profiling functions links no block or profile code.

```c
if (eapp_profile_active())
    eapp_profile_section("physics", bodies_updated);
```

Use a static section name of up to 23 printable ASCII bytes and omit personal
data. The unit is up to the app. A VM can also report its current location with
`eapp_profile_location(function, offset, native)`, using a bytecode offset
relative to the function and -1 outside a native call. The recorder samples
the last section and location independently. Expensive measurements belong
inside the active check.

Homebrew recognizes the versioned block after the image header and any
RepriseOS-only block. It sets the callback only for opted-in homebrew
images. The recorder can start and stop while the app runs.
