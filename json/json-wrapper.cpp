#include <falcon-typing/FFIHelpers.hpp>
#include <falcon-typing/FalconRuntime.hpp>

#include <nlohmann/json.hpp>

#include <memory>
#include <string>

using namespace falcon::typing;
using namespace falcon::typing::ffi::wrapper;

using JsonSP = std::shared_ptr<nlohmann::json>;

static JsonSP get_json(const FalconParamEntry *p, int32_t pc,
                       const char *key = "this") {
  return get_opaque<nlohmann::json>(p, pc, key);
}

static std::shared_ptr<StructInstance> make_json(JsonSP json) {
  auto result = std::make_shared<StructInstance>("JSON");
  result->native_handle = std::static_pointer_cast<void>(json);
  return result;
}

static std::shared_ptr<ArrayValue>
get_array(const FalconParamEntry *p, int32_t pc, const char *key = "this") {
  // get_opaque<ArrayValue> reads ptr as shared_ptr<void>* and
  // static_pointer_cast<ArrayValue> back — see pack_array below.
  return get_opaque<ArrayValue>(p, pc, key);
}

// Pack an ArrayValue result using shared_ptr<void>* so that:
//   (a) engine::unpack_results' else-branch can reinterpret it correctly, and
//   (b) get_opaque<ArrayValue> can static_pointer_cast it back safely.
static void pack_array(std::shared_ptr<ArrayValue> arr, FalconResultSlot *out,
                       int32_t *oc) {
  out[0] = {};
  out[0].tag = FALCON_TYPE_OPAQUE;
  out[0].value.opaque.type_name = "Array";
  // Store as shared_ptr<void>* — the aliasing constructor preserves the
  // ArrayValue* inside the control block so static_pointer_cast<ArrayValue>
  // in get_opaque recovers the correct pointer without UB.
  out[0].value.opaque.ptr =
      new std::shared_ptr<void>(std::static_pointer_cast<void>(arr));
  out[0].value.opaque.deleter = [](void *p) {
    delete static_cast<std::shared_ptr<void> *>(p);
  };
  *oc = 1;
}

static std::shared_ptr<ArrayValue>
make_string_array(const std::vector<std::string> &strings) {
  auto arr = std::make_shared<ArrayValue>();

  for (const auto &s : strings) {
    arr->elements.push_back(s);
  }

  return arr;
}

static std::shared_ptr<StructInstance>
make_array_struct(std::shared_ptr<ArrayValue> arr,
                  const std::string &type_name) {
  auto inst = std::make_shared<StructInstance>(type_name);

  inst->native_handle = std::static_pointer_cast<void>(arr);

  return inst;
}

static std::shared_ptr<StructInstance> make_err(const std::string &message,
                                                bool fatal = false) {
  auto err = std::make_shared<StructInstance>("Err");
  err->set_field("message", message);
  err->set_field("fatal", fatal);
  return err;
}

static std::shared_ptr<StructInstance> make_nil_err() { return nullptr; }

static std::shared_ptr<StructInstance> json_error(const std::string &operation,
                                                  const std::string &message) {
  return make_err("JSON." + operation + ": " + message);
}

extern "C" {

void STRUCTJSONNewNull(const FalconParamEntry *, int32_t, FalconResultSlot *out,
                       int32_t *oc) {
  auto json = std::make_shared<nlohmann::json>(nullptr);

  pack_results(FunctionResult{make_json(json)}, out, 16, oc);
}

void STRUCTJSONNewObject(const FalconParamEntry *, int32_t,
                         FalconResultSlot *out, int32_t *oc) {
  pack_results(FunctionResult{make_json(
                   std::make_shared<nlohmann::json>(nlohmann::json::object()))},
               out, 16, oc);
}

void STRUCTJSONNewArray(const FalconParamEntry *, int32_t,
                        FalconResultSlot *out, int32_t *oc) {
  pack_results(FunctionResult{make_json(
                   std::make_shared<nlohmann::json>(nlohmann::json::array()))},
               out, 16, oc);
}

void STRUCTJSONNewString(const FalconParamEntry *p, int32_t pc,
                         FalconResultSlot *out, int32_t *oc) {
  auto pm = unpack_params(p, pc);

  auto value = std::get<std::string>(pm.at("value"));

  auto json = std::make_shared<nlohmann::json>(value);

  pack_results(FunctionResult{make_json(json)}, out, 16, oc);
}

void STRUCTJSONNewInt(const FalconParamEntry *p, int32_t pc,
                      FalconResultSlot *out, int32_t *oc) {
  auto pm = unpack_params(p, pc);

  int64_t value = std::get<int64_t>(pm.at("value"));

  auto json = std::make_shared<nlohmann::json>(value);

  pack_results(FunctionResult{make_json(json)}, out, 16, oc);
}

void STRUCTJSONNewFloat(const FalconParamEntry *p, int32_t pc,
                        FalconResultSlot *out, int32_t *oc) {
  auto pm = unpack_params(p, pc);

  double value = std::get<double>(pm.at("value"));

  auto json = std::make_shared<nlohmann::json>(value);

  pack_results(FunctionResult{make_json(json)}, out, 16, oc);
}

void STRUCTJSONNewBool(const FalconParamEntry *p, int32_t pc,
                       FalconResultSlot *out, int32_t *oc) {
  auto pm = unpack_params(p, pc);

  bool value = std::get<bool>(pm.at("value"));

  auto json = std::make_shared<nlohmann::json>(value);

  pack_results(FunctionResult{make_json(json)}, out, 16, oc);
}

void STRUCTJSONParse(const FalconParamEntry *p, int32_t pc,
                     FalconResultSlot *out, int32_t *oc) {
  auto pm = unpack_params(p, pc);

  auto text = std::get<std::string>(pm.at("text"));

  try {

    auto json = std::make_shared<nlohmann::json>(nlohmann::json::parse(text));

    pack_results(FunctionResult{make_json(json), nullptr}, out, 16, oc);

  } catch (const std::exception &e) {

    pack_results(FunctionResult{nullptr, make_err(std::string("JSON.Parse: ") +
                                                  e.what())},
                 out, 16, oc);
  }
}

void STRUCTJSONDump(const FalconParamEntry *p, int32_t pc,
                    FalconResultSlot *out, int32_t *oc) {
  auto json = get_json(p, pc);

  pack_results(FunctionResult{json->dump()}, out, 16, oc);
}

void STRUCTJSONPrettyDump(const FalconParamEntry *p, int32_t pc,
                          FalconResultSlot *out, int32_t *oc) {
  auto pm = unpack_params(p, pc);

  auto json = get_json(p, pc);

  int64_t indent = std::get<int64_t>(pm.at("indent"));

  try {

    pack_results(FunctionResult{json->dump(static_cast<int>(indent)), nullptr},
                 out, 16, oc);

  } catch (const std::exception &e) {

    pack_results(FunctionResult{nullptr, json_error("PrettyDump", e.what())},
                 out, 16, oc);
  }
}

void STRUCTJSONIsNull(const FalconParamEntry *p, int32_t pc,
                      FalconResultSlot *out, int32_t *oc) {
  auto json = get_json(p, pc);

  pack_results(FunctionResult{json->is_null()}, out, 16, oc);
}

void STRUCTJSONIsObject(const FalconParamEntry *p, int32_t pc,
                        FalconResultSlot *out, int32_t *oc) {
  auto json = get_json(p, pc);

  pack_results(FunctionResult{json->is_object()}, out, 16, oc);
}

void STRUCTJSONIsArray(const FalconParamEntry *p, int32_t pc,
                       FalconResultSlot *out, int32_t *oc) {
  auto json = get_json(p, pc);

  pack_results(FunctionResult{json->is_array()}, out, 16, oc);
}

void STRUCTJSONIsString(const FalconParamEntry *p, int32_t pc,
                        FalconResultSlot *out, int32_t *oc) {
  auto json = get_json(p, pc);

  pack_results(FunctionResult{json->is_string()}, out, 16, oc);
}

void STRUCTJSONIsNumber(const FalconParamEntry *p, int32_t pc,
                        FalconResultSlot *out, int32_t *oc) {
  auto json = get_json(p, pc);

  pack_results(FunctionResult{json->is_number()}, out, 16, oc);
}

void STRUCTJSONIsBool(const FalconParamEntry *p, int32_t pc,
                      FalconResultSlot *out, int32_t *oc) {
  auto json = get_json(p, pc);

  pack_results(FunctionResult{json->is_boolean()}, out, 16, oc);
}

void STRUCTJSONContains(const FalconParamEntry *p, int32_t pc,
                        FalconResultSlot *out, int32_t *oc) {
  auto pm = unpack_params(p, pc);

  auto json = get_json(p, pc);

  auto key = std::get<std::string>(pm.at("key"));

  bool contains = json->contains(key);

  pack_results(FunctionResult{contains}, out, 16, oc);
}

void STRUCTJSONSet(const FalconParamEntry *p, int32_t pc, FalconResultSlot *out,
                   int32_t *oc) {
  auto pm = unpack_params(p, pc);

  auto json = get_json(p, pc);

  auto value = get_json(p, pc, "value");

  auto key = std::get<std::string>(pm.at("key"));

  (*json)[key] = *value;

  out[0] = {};
  out[0].tag = FALCON_TYPE_NIL;
  *oc = 1;
}

void STRUCTJSONGet(const FalconParamEntry *p, int32_t pc, FalconResultSlot *out,
                   int32_t *oc) {
  auto pm = unpack_params(p, pc);

  auto json = get_json(p, pc);

  auto key = std::get<std::string>(pm.at("key"));

  auto iter = json->find(key);

  if (iter == json->end()) {

    pack_results(FunctionResult{nullptr, make_err("JSON.Get: key '" + key +
                                                  "' not found")},
                 out, 16, oc);

    return;
  }

  pack_results(
      FunctionResult{make_json(std::make_shared<nlohmann::json>(*iter)),
                     nullptr},
      out, 16, oc);
}

void STRUCTJSONErase(const FalconParamEntry *p, int32_t pc,
                     FalconResultSlot *out, int32_t *oc) {
  auto pm = unpack_params(p, pc);

  auto json = get_json(p, pc);

  auto key = std::get<std::string>(pm.at("key"));

  json->erase(key);

  out[0] = {};
  out[0].tag = FALCON_TYPE_NIL;
  *oc = 1;
}

void STRUCTJSONKeys(const FalconParamEntry *p, int32_t pc,
                    FalconResultSlot *out, int32_t *oc) {
  auto json = get_json(p, pc);

  auto keys = std::make_shared<ArrayValue>();

  for (auto iter = json->begin(); iter != json->end(); ++iter) {
    keys->elements.push_back(iter.key());
  }

  pack_results(FunctionResult{make_array_struct(keys, "Array<string>")}, out,
               16, oc);
}

void STRUCTJSONPushBack(const FalconParamEntry *p, int32_t pc,
                        FalconResultSlot *out, int32_t *oc) {
  auto json = get_json(p, pc);

  auto value = get_json(p, pc, "value");

  json->push_back(*value);

  out[0] = {};
  out[0].tag = FALCON_TYPE_NIL;
  *oc = 1;
}

void STRUCTJSONGetIndex(const FalconParamEntry *p, int32_t pc,
                        FalconResultSlot *out, int32_t *oc) {
  auto pm = unpack_params(p, pc);

  auto json = get_json(p, pc);

  int64_t index = std::get<int64_t>(pm.at("index"));

  if (!json->is_array()) {

    pack_results(FunctionResult{nullptr, json_error("GetIndex",
                                                    "value is not an array")},
                 out, 16, oc);

    return;
  }

  if (index < 0 || static_cast<size_t>(index) >= json->size()) {

    pack_results(
        FunctionResult{nullptr,
                       json_error("GetIndex", "index " + std::to_string(index) +
                                                  " out of bounds")},
        out, 16, oc);

    return;
  }

  pack_results(FunctionResult{make_json(std::make_shared<nlohmann::json>(
                                  (*json)[static_cast<size_t>(index)])),
                              nullptr},
               out, 16, oc);
}

void STRUCTJSONSetIndex(const FalconParamEntry *p, int32_t pc,
                        FalconResultSlot *out, int32_t *oc) {
  auto pm = unpack_params(p, pc);

  auto json = get_json(p, pc);

  auto value = get_json(p, pc, "value");

  int64_t index = std::get<int64_t>(pm.at("index"));

  if (json->is_array() && index >= 0 &&
      static_cast<size_t>(index) < json->size()) {

    (*json)[static_cast<size_t>(index)] = *value;
  }

  out[0] = {};
  out[0].tag = FALCON_TYPE_NIL;
  *oc = 1;
}

void STRUCTJSONEraseIndex(const FalconParamEntry *p, int32_t pc,
                          FalconResultSlot *out, int32_t *oc) {
  auto pm = unpack_params(p, pc);

  auto json = get_json(p, pc);

  int64_t index = std::get<int64_t>(pm.at("index"));

  if (json->is_array() && index >= 0 &&
      static_cast<size_t>(index) < json->size()) {

    json->erase(json->begin() + static_cast<long>(index));
  }

  out[0] = {};
  out[0].tag = FALCON_TYPE_NIL;
  *oc = 1;
}

void STRUCTJSONSize(const FalconParamEntry *p, int32_t pc,
                    FalconResultSlot *out, int32_t *oc) {
  auto json = get_json(p, pc);

  pack_results(FunctionResult{static_cast<int64_t>(json->size())}, out, 16, oc);
}

void STRUCTJSONAsString(const FalconParamEntry *p, int32_t pc,
                        FalconResultSlot *out, int32_t *oc) {
  auto json = get_json(p, pc);

  try {

    pack_results(FunctionResult{json->get<std::string>(), nullptr}, out, 16,
                 oc);

  } catch (const std::exception &e) {

    pack_results(
        FunctionResult{std::string(""), json_error("AsString", e.what())}, out,
        16, oc);
  }
}

void STRUCTJSONAsInt(const FalconParamEntry *p, int32_t pc,
                     FalconResultSlot *out, int32_t *oc) {
  auto json = get_json(p, pc);

  try {

    pack_results(
        FunctionResult{static_cast<int64_t>(json->get<int64_t>()), nullptr},
        out, 16, oc);

  } catch (const std::exception &e) {

    pack_results(
        FunctionResult{static_cast<int64_t>(0), json_error("AsInt", e.what())},
        out, 16, oc);
  }
}

void STRUCTJSONAsFloat(const FalconParamEntry *p, int32_t pc,
                       FalconResultSlot *out, int32_t *oc) {
  auto json = get_json(p, pc);

  try {

    pack_results(
        FunctionResult{static_cast<double>(json->get<double>()), nullptr}, out,
        16, oc);

  } catch (const std::exception &e) {

    pack_results(FunctionResult{0.0, json_error("AsFloat", e.what())}, out, 16,
                 oc);
  }
}

void STRUCTJSONAsBool(const FalconParamEntry *p, int32_t pc,
                      FalconResultSlot *out, int32_t *oc) {
  auto json = get_json(p, pc);

  try {

    pack_results(FunctionResult{json->get<bool>(), nullptr}, out, 16, oc);

  } catch (const std::exception &e) {

    pack_results(FunctionResult{false, json_error("AsBool", e.what())}, out, 16,
                 oc);
  }
}
}
