# falcon/error

Built-in error type for Falcon.

`Error` is a thin wrapper around Falcon's internal runtime `ErrorObject`
representation. It is used to represent failures, validation results, and
test assertions throughout the standard library.

---

## Installation

```fal
import "github.com/falcon-autotuning/std-lib/error@v1.2.6"
```

In your `falcon.yml`:

```yaml
dependencies:
  - error
```

---

## Type

```fal
struct Error { ... }
```

An `Error` contains:

- an error message
- a fatal flag indicating whether execution should be considered unrecoverable

Internally, `Error` wraps Falcon's builtin runtime error type.

---

## Routines

### `New(string message) -> (Error err)`

Creates a non-fatal error.

```fal
Error err = Error.New("Invalid input");
```

Non-fatal errors are typically used for validation failures, failed
assertions, or recoverable conditions.

---

### `NewFatal(string message) -> (Error err)`

Creates a fatal error.

```fal
Error err = Error.NewFatal("Disk corruption detected");
```

Fatal errors represent unrecoverable failures.

---

### `Message() -> (string message)`

Returns the error message.

```fal
Error err = Error.New("Missing configuration");

string msg = err.Message();
```

---

### `IsFatal() -> (bool fatal)`

Returns whether the error is fatal.

```fal
Error err = Error.NewFatal("System failure");

bool fatal = err.IsFatal();
```

---

## Common usage

Errors are frequently returned from helper routines and testing utilities.

```fal
Error err = Error.New("Value must be positive");

string message = err.Message();
bool fatal = err.IsFatal();
```

---

## Creating recoverable errors

```fal
Error err = Error.New(
    "Parameter 'iterations' must be greater than zero"
);
```

```fal
bool fatal = err.IsFatal(); // false
```

---

## Creating fatal errors

```fal
Error err = Error.NewFatal(
    "Unable to initialize runtime"
);
```

```fal
bool fatal = err.IsFatal(); // true
```

---

## Accessing error information

```fal
Error err = Error.New("File not found");

string message = err.Message();
bool fatal = err.IsFatal();
```

---

## Assignment semantics

Errors are ordinary Falcon values and may be assigned, passed, and returned.

```fal
Error original =
    Error.New("Something went wrong");

Error copy =
    original;

string message =
    copy.Message();
```

---

## Testing integration

The Falcon testing framework uses `Error` values extensively.

```fal
Error err =
    t.ExpectTrue(
        value > 0,
        "value must be positive"
    );
```

```fal
Error err =
    t.ExpectIntEq(
        actual,
        expected,
        "values match"
    );
```
