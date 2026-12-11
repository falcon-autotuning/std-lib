# falcon/json

JSON parsing, serialization, and manipulation utilities for Falcon.

---

## Installation

```fal
import "libs/json/json.fal";
```

---

## Overview

The JSON library provides a native JSON value type supporting:

- Objects
- Arrays
- Strings
- Numbers
- Booleans
- Null values

JSON values can be created programmatically, parsed from strings, modified in-place, and serialized back to text.

The API is intentionally similar to common JSON libraries found in Python (`json`), JavaScript, and C++ (`nlohmann::json`).

---

# Construction

## `JSON.NewNull() -> (JSON value)`

Creates a JSON null value.

```fal
JSON value = JSON.NewNull();
```

---

## `JSON.NewObject() -> (JSON value)`

Creates an empty JSON object.

```fal
JSON obj = JSON.NewObject();
```

---

## `JSON.NewArray() -> (JSON value)`

Creates an empty JSON array.

```fal
JSON arr = JSON.NewArray();
```

---

## `JSON.NewString(string value) -> (JSON json)`

Creates a JSON string value.

```fal
JSON name = JSON.NewString("sensor1");
```

---

## `JSON.NewInt(int value) -> (JSON json)`

Creates a JSON integer value.

```fal
JSON count = JSON.NewInt(42);
```

---

## `JSON.NewFloat(float value) -> (JSON json)`

Creates a JSON floating-point value.

```fal
JSON voltage = JSON.NewFloat(0.125);
```

---

## `JSON.NewBool(bool value) -> (JSON json)`

Creates a JSON boolean value.

```fal
JSON enabled = JSON.NewBool(true);
```

---

## `JSON.Parse(string text) -> (JSON json, Err err)`

Parses a JSON string.

Returns an error if the input is not valid JSON.

```fal
JSON obj;
Err err;

obj, err =
    JSON.Parse(
        "{\"sensor\":\"S1\"}"
    );

if (err != nil) {
    terminal;
}
```

---

# Serialization

## `Dump() -> (string text)`

Serializes a JSON value into compact JSON text.

```fal
JSON obj = JSON.NewObject();

obj.Set(
    "sensor",
    JSON.NewString("S1")
);

string text =
    obj.Dump();
```

Result:

```json
{"sensor":"S1"}
```

---

## `PrettyDump(int indent = 4) -> (string text, Err err)`

Serializes a JSON value into formatted JSON text.

```fal
string text;
Err err;

text, err =
    obj.PrettyDump(2);
```

Result:

```json
{
  "sensor": "S1"
}
```

---

# Type Inspection

## `IsNull() -> (bool correct)`

```fal
bool nullValue =
    JSON.NewNull().IsNull();
```

---

## `IsObject() -> (bool correct)`

```fal
bool objectValue =
    JSON.NewObject().IsObject();
```

---

## `IsArray() -> (bool correct)`

```fal
bool arrayValue =
    JSON.NewArray().IsArray();
```

---

## `IsString() -> (bool correct)`

```fal
bool stringValue =
    JSON.NewString("abc").IsString();
```

---

## `IsNumber() -> (bool correct)`

Returns true for both integer and floating-point values.

```fal
bool number =
    JSON.NewInt(5).IsNumber();
```

---

## `IsBool() -> (bool correct)`

```fal
bool boolean =
    JSON.NewBool(true).IsBool();
```

---

# Object Access

## `Contains(string key) -> (bool contains)`

Checks whether an object contains a key.

```fal
JSON obj =
    JSON.NewObject();

obj.Set(
    "sensor",
    JSON.NewString("S1")
);

bool contains =
    obj.Contains("sensor");
```

---

## `Set(string key, JSON value) -> ()`

Adds or replaces an object field.

```fal
JSON obj =
    JSON.NewObject();

obj.Set(
    "sample_count",
    JSON.NewInt(1000)
);
```

---

## `Get(string key) -> (JSON value, Err err)`

Retrieves a field from an object.

Returns an error if the key does not exist.

```fal
JSON value;
Err err;

value, err =
    obj.Get("sample_count");
```

---

## `Erase(string key) -> ()`

Removes a field from an object.

```fal
obj.Erase("sample_count");
```

---

## `Keys() -> (Array<string> keys)`

Returns all keys contained within an object.

```fal
Array<string> keys =
    obj.Keys();
```

For the object:

```json
{
    "a": 1,
    "b": 2
}
```

the returned array contains:

```text
["a", "b"]
```

---

# Array Access

## `PushBack(JSON value) -> ()`

Appends a value to a JSON array.

```fal
JSON arr =
    JSON.NewArray();

arr.PushBack(
    JSON.NewInt(1)
);

arr.PushBack(
    JSON.NewInt(2)
);
```

---

## `GetIndex(int index) -> (JSON value, Err err)`

Retrieves an array element.

Returns an error if the index is out of bounds.

```fal
JSON value;
Err err;

value, err =
    arr.GetIndex(0);
```

---

## `SetIndex(int index, JSON value) -> ()`

Replaces an array element.

```fal
arr.SetIndex(
    0,
    JSON.NewInt(5)
);
```

---

## `EraseIndex(int index) -> ()`

Removes an array element.

```fal
arr.EraseIndex(0);
```

---

## `Size() -> (int size)`

Returns the number of fields in an object or elements in an array.

```fal
int size =
    arr.Size();
```

---

# Conversion

## `AsString() -> (string value, Err err)`

Converts a JSON string into a Falcon string.

Returns an error if the value is not a string.

```fal
string name;
Err err;

name, err =
    JSON.NewString("S1")
        .AsString();
```

---

## `AsInt() -> (int value, Err err)`

Converts a JSON number into a Falcon integer.

Returns an error if the value is not numeric.

```fal
int count;
Err err;

count, err =
    JSON.NewInt(42)
        .AsInt();
```

---

## `AsFloat() -> (float value, Err err)`

Converts a JSON number into a Falcon float.

Returns an error if the value is not numeric.

```fal
float voltage;
Err err;

voltage, err =
    JSON.NewFloat(0.25)
        .AsFloat();
```

---

## `AsBool() -> (bool value, Err err)`

Converts a JSON boolean into a Falcon boolean.

Returns an error if the value is not a boolean.

```fal
bool enabled;
Err err;

enabled, err =
    JSON.NewBool(true)
        .AsBool();
```

---

# Nested Objects

Objects and arrays may be nested arbitrarily.

```fal
JSON sensor =
    JSON.NewObject();

sensor.Set(
    "name",
    JSON.NewString("S1")
);

sensor.Set(
    "transitions",
    JSON.NewInt(3)
);

JSON root =
    JSON.NewObject();

root.Set(
    "sensor",
    sensor
);

string text =
    root.PrettyDump(2);
```

Produces:

```json
{
  "sensor": {
    "name": "S1",
    "transitions": 3
  }
}
```

---

# Full Example

```fal
import "libs/json/json.fal";

autotuner JSONDemo -> (bool success) {

    success = false;

    start -> run;

    state run {

        JSON sensor =
            JSON.NewObject();

        sensor.Set(
            "name",
            JSON.NewString("S1")
        );

        sensor.Set(
            "transitions",
            JSON.NewInt(1)
        );

        JSON root =
            JSON.NewObject();

        root.Set(
            "sensor",
            sensor
        );

        string text =
            root.Dump();

        JSON parsed;
        Err err;

        parsed, err =
            JSON.Parse(text);

        if (err != nil) {
            terminal;
        }

        success = true;

        terminal;
    }
}
```

---

## Common Use Cases

- Device configuration files
- Measurement requests
- Measurement responses
- Database-backed characteristics
- Serialization of Falcon structs
- Interoperability with external services
- Storage of experiment metadata
- Structured logging
- Configuration-driven autotuning workflows
