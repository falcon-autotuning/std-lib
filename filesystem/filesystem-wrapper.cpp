#define FALCON_IMPLEMENT_RUNTIME_HOOK
#include <cstdint>
#include <falcon-typing/FFIHelpers.hpp>
#include <falcon-typing/FalconRuntime.hpp>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <memory>
#include <string>
#include <system_error>
#include <vector>

using namespace falcon::typing;
using namespace falcon::typing::ffi::wrapper;
namespace fs = std::filesystem;

namespace {
using SI = std::shared_ptr<StructInstance>;
SI make_path(const fs::path &p) {
  auto value = std::make_shared<StructInstance>("Path");
  value->set_field("_value", p.string());
  return value;
}
SI make_err(const std::string &msg) {
  auto value = std::make_shared<StructInstance>("Err");
  value->set_field("message", msg);
  value->set_field("fatal", false);
  return value;
}
void pack_error(const std::string &op, const std::error_code &ec,
                FalconResultSlot *out, int32_t *oc) {
  if (ec) {
    pack_results(
        FunctionResult{make_err("Directory." + op + ": " + ec.message())}, out,
        16, oc);
  } else {
    pack_results(FunctionResult{nullptr}, out, 16, oc);
  }
}
static SI directory_error(const std::string &operation,
                          const std::string &message) {
  return make_err("Directory." + operation + ": " + message);
}
std::string string_arg(const FalconParamEntry *p, int32_t pc,
                       const char *name) {
  auto pm = unpack_params(p, pc);
  return std::get<std::string>(pm.at(name));
}
void error_result(const std::string &op, const std::error_code &ec,
                  FalconResultSlot *out, int32_t *oc) {
  if (ec) {
    pack_results(FunctionResult{make_err("File." + op + ": " + ec.message())},
                 out, 16, oc);
  } else {
    pack_results(FunctionResult{nullptr}, out, 16, oc);
  }
}
std::string path_arg(const FalconParamEntry *p, int32_t pc, const char *name) {
  auto pm = unpack_params(p, pc);

  auto it = pm.find(name);

  if (it == pm.end()) {
    throw std::runtime_error("Filesystem FFI: missing parameter '" +
                             std::string(name) + "'");
  }

  const auto *path = std::get_if<SI>(&it->second);

  if (!path) {
    throw std::runtime_error("Filesystem FFI: parameter '" + std::string(name) +
                             "' expected Path, received " +
                             get_runtime_type_name(it->second));
  }

  if (!*path) {
    throw std::runtime_error("Filesystem FFI: parameter '" + std::string(name) +
                             "' is a null Path");
  }

  RuntimeValue value = (*path)->get_field("_value");

  const auto *str = std::get_if<std::string>(&value);

  if (!str) {
    throw std::runtime_error(
        "Filesystem FFI: Path._value expected string, received " +
        get_runtime_type_name(value));
  }

  return *str;
}
#define PACK(...) pack_results(FunctionResult{__VA_ARGS__}, out, 16, oc)
#define SIGNATURE                                                              \
  const FalconParamEntry *p, int32_t pc, FalconResultSlot *out, int32_t *oc
} // namespace
extern "C" {
void STRUCTPathNew(SIGNATURE) {
  auto pm = unpack_params(p, pc);
  PACK(make_path(fs::path(std::get<std::string>(pm.at("value")))));
}
void STRUCTPathString(SIGNATURE) { PACK(path_arg(p, pc, "this")); }
void STRUCTPathIsAbsolute(SIGNATURE) {
  PACK(fs::path(path_arg(p, pc, "this")).is_absolute());
}
void STRUCTPathIsRelative(SIGNATURE) {
  PACK(fs::path(path_arg(p, pc, "this")).is_relative());
}
void STRUCTPathFilename(SIGNATURE) {
  PACK(fs::path(path_arg(p, pc, "this")).filename().string());
}
void STRUCTPathExtension(SIGNATURE) {
  PACK(fs::path(path_arg(p, pc, "this")).extension().string());
}
void STRUCTPathStem(SIGNATURE) {
  PACK(fs::path(path_arg(p, pc, "this")).stem().string());
}
void STRUCTPathParent(SIGNATURE) {
  PACK(make_path(fs::path(path_arg(p, pc, "this")).parent_path()));
}
void STRUCTPathJoin(SIGNATURE) {
  PACK(make_path(fs::path(path_arg(p, pc, "this")) /
                 fs::path(path_arg(p, pc, "other"))));
}
void STRUCTPathNormalize(SIGNATURE) {
  PACK(make_path(fs::path(path_arg(p, pc, "this")).lexically_normal()));
}
void STRUCTPathAbsolute(SIGNATURE) {
  std::error_code ec;

  auto value = fs::absolute(fs::path(path_arg(p, pc, "this")), ec);

  if (ec) {
    PACK(nullptr, make_err("Path.Absolute: " + ec.message()));
  } else {
    PACK(make_path(value), nullptr);
  }
}
void STRUCTPathExists(SIGNATURE) {
  try {
    const std::string path = path_arg(p, pc, "this");

    std::error_code ec;

    const bool exists = fs::exists(fs::path(path), ec);

    if (ec) {
      PACK(false, make_err("Path.Exists: filesystem error for '" + path +
                           "': " + ec.message()));
      return;
    }

    PACK(exists, nullptr);

  } catch (const std::exception &e) {
    PACK(false, make_err(std::string("Path.Exists: ") + e.what()));
  }
}

void STRUCTPathIsFile(SIGNATURE) {
  std::error_code ec;

  bool value = fs::is_regular_file(path_arg(p, pc, "this"), ec);

  if (ec) {
    PACK(false, make_err("Path.IsFile: " + ec.message()));
  } else {
    PACK(value, nullptr);
  }
}

void STRUCTPathIsDirectory(SIGNATURE) {
  std::error_code ec;

  bool value = fs::is_directory(path_arg(p, pc, "this"), ec);

  if (ec) {
    PACK(false, make_err("Path.IsDirectory: " + ec.message()));
  } else {
    PACK(value, nullptr);
  }
}
void STRUCTFileReadText(SIGNATURE) {
  auto path = path_arg(p, pc, "path");
  std::ifstream file(path, std::ios::binary);
  if (!file) {
    PACK(std::string{}, make_err("File.ReadText: cannot open " + path));
    return;
  }
  std::string content((std::istreambuf_iterator<char>(file)),
                      std::istreambuf_iterator<char>());
  if (file.bad()) {
    PACK(std::string{}, make_err("File.ReadText: read failed: " + path));
    return;
  }
  PACK(content, nullptr);
}
void STRUCTFileWriteText(SIGNATURE) {
  const auto path = path_arg(p, pc, "path");
  const auto content = string_arg(p, pc, "content");

  if (content.size() >
      static_cast<size_t>(std::numeric_limits<std::streamsize>::max())) {
    PACK(make_err("File.WriteText: content too large"));
    return;
  }

  std::ofstream file(path, std::ios::binary | std::ios::trunc);

  if (!file.is_open()) {
    PACK(make_err("File.WriteText: cannot open " + path));
    return;
  }

  file.write(content.data(), static_cast<std::streamsize>(content.size()));

  if (!file.good()) {
    PACK(make_err("File.WriteText: write failed: " + path));
    return;
  }

  file.close();

  if (file.fail()) {
    PACK(make_err("File.WriteText: close failed: " + path));
    return;
  }

  PACK(nullptr);
}
void STRUCTFileAppendText(SIGNATURE) {
  const auto path = path_arg(p, pc, "path");
  const auto content = string_arg(p, pc, "content");

  if (content.size() >
      static_cast<size_t>(std::numeric_limits<std::streamsize>::max())) {
    PACK(make_err("File.AppendText: content too large"));
    return;
  }

  std::ofstream file(path, std::ios::binary | std::ios::app);

  if (!file.is_open()) {
    PACK(make_err("File.AppendText: cannot open " + path));
    return;
  }

  file.write(content.data(), static_cast<std::streamsize>(content.size()));

  if (!file.good()) {
    PACK(make_err("File.AppendText: write failed: " + path));
    return;
  }

  file.close();

  if (file.fail()) {
    PACK(make_err("File.AppendText: close failed: " + path));
    return;
  }

  PACK(nullptr);
}
void STRUCTFileReadBytes(SIGNATURE) {
  const auto path = path_arg(p, pc, "path");

  std::ifstream file(path, std::ios::binary);

  if (!file.is_open()) {
    PACK(nullptr, make_err("File.ReadBytes: cannot open " + path));
    return;
  }

  auto array = std::make_shared<ArrayValue>("int");

  char ch;

  while (file.get(ch)) {
    const int64_t value = static_cast<int64_t>(static_cast<unsigned char>(ch));

    array->elements.push_back(value);
  }

  if (file.bad()) {
    PACK(nullptr, make_err("File.ReadBytes: read failed: " + path));
    return;
  }

  auto result = std::make_shared<StructInstance>("Array<int>");

  result->native_handle = std::static_pointer_cast<void>(array);

  PACK(result, nullptr);
}
void STRUCTFileWriteBytes(SIGNATURE) {
  try {
    auto path = path_arg(p, pc, "path");

    auto array = get_opaque<ArrayValue>(p, pc, "bytes");

    if (!array) {
      PACK(make_err("File.WriteBytes: null Array<int> handle"));
      return;
    }

    std::vector<char> bytes;

    bytes.reserve(array->elements.size());

    for (size_t i = 0; i < array->elements.size(); ++i) {
      const RuntimeValue &element = array->elements[i];

      if (std::holds_alternative<std::nullptr_t>(element)) {
        PACK(make_err("File.WriteBytes: element " + std::to_string(i) +
                      " is nil; expected int"));
        return;
      }

      const auto *integer = std::get_if<int64_t>(&element);

      if (!integer) {
        PACK(make_err("File.WriteBytes: element " + std::to_string(i) +
                      " has type " + get_runtime_type_name(element) +
                      "; expected int"));
        return;
      }

      if (*integer < 0 || *integer > 255) {
        PACK(make_err("File.WriteBytes: element " + std::to_string(i) +
                      " must be between 0 and 255"));
        return;
      }

      bytes.push_back(static_cast<char>(static_cast<unsigned char>(*integer)));
    }

    if (bytes.size() >
        static_cast<size_t>(std::numeric_limits<std::streamsize>::max())) {
      PACK(make_err("File.WriteBytes: data too large"));
      return;
    }

    std::ofstream file(path, std::ios::binary | std::ios::trunc);

    if (!file.is_open()) {
      PACK(make_err("File.WriteBytes: cannot open " + path));
      return;
    }

    file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));

    if (!file.good()) {
      PACK(make_err("File.WriteBytes: write failed: " + path));
      return;
    }

    file.close();

    if (file.fail()) {
      PACK(make_err("File.WriteBytes: close failed: " + path));
      return;
    }

    PACK(nullptr);

  } catch (const std::exception &e) {
    PACK(make_err(std::string("File.WriteBytes: ") + e.what()));
  }
}
void STRUCTFileRemove(SIGNATURE) {
  const auto path = path_arg(p, pc, "path");

  std::error_code ec;

  const auto status = fs::symlink_status(path, ec);

  if (ec) {
    PACK(make_err("File.Remove: symlink_status failed for '" + path +
                  "': " + ec.message()));
    return;
  }

  if (fs::is_directory(status)) {
    PACK(make_err("File.Remove: path is a directory: " + path));
    return;
  }

  const bool removed = fs::remove(path, ec);

  if (ec) {
    PACK(make_err("File.Remove: remove failed for '" + path +
                  "': " + ec.message()));
    return;
  }

  if (!removed) {
    PACK(make_err("File.Remove: filesystem reported no removal: " + path));
    return;
  }

  PACK(nullptr);
}
void STRUCTFileCopy(SIGNATURE) {
  auto source = path_arg(p, pc, "source");
  auto destination = path_arg(p, pc, "destination");
  std::error_code ec;
  fs::copy_file(source, destination, fs::copy_options::overwrite_existing, ec);
  error_result("Copy", ec, out, oc);
}
void STRUCTFileMove(SIGNATURE) {
  auto source = path_arg(p, pc, "source");
  auto destination = path_arg(p, pc, "destination");
  std::error_code ec;
  fs::rename(source, destination, ec);
  error_result("Move", ec, out, oc);
}
void STRUCTDirectoryCreate(SIGNATURE) {
  std::error_code ec;
  fs::create_directory(path_arg(p, pc, "path"), ec);
  pack_error("Create", ec, out, oc);
}
void STRUCTDirectoryCreateAll(SIGNATURE) {
  std::error_code ec;
  fs::create_directories(path_arg(p, pc, "path"), ec);
  pack_error("CreateAll", ec, out, oc);
}
void STRUCTDirectoryRemove(SIGNATURE) {
  auto path = path_arg(p, pc, "path");
  std::error_code ec;
  auto status = fs::symlink_status(path, ec);
  if (ec) {
    pack_error("Remove", ec, out, oc);
    return;
  }
  if (!fs::is_directory(status)) {
    PACK(make_err("Directory.Remove: not a directory: " + path));
    return;
  }
  fs::remove(path, ec);
  pack_error("Remove", ec, out, oc);
}
void STRUCTDirectoryRemoveAll(SIGNATURE) {
  auto path = path_arg(p, pc, "path");
  if (path.empty()) {
    PACK(make_err("Directory.RemoveAll: empty path"));
    return;
  }
  std::error_code ec;
  auto absolute = fs::absolute(path, ec);
  if (ec) {
    pack_error("RemoveAll", ec, out, oc);
    return;
  }
  absolute = absolute.lexically_normal();
  if (absolute == absolute.root_path()) {
    PACK(make_err("Directory.RemoveAll: refusing to remove filesystem root"));
    return;
  }
  fs::remove_all(path, ec);
  pack_error("RemoveAll", ec, out, oc);
}
void STRUCTDirectoryList(SIGNATURE) {
  std::error_code ec;
  fs::directory_iterator it(path_arg(p, pc, "path"), ec), end;
  if (ec) {
    PACK(nullptr, make_err("Directory.List: " + ec.message()));
    return;
  }
  std::vector<fs::path> paths;
  for (; it != end; it.increment(ec)) {
    if (ec)
      break;
    paths.push_back(it->path());
  }
  if (ec) {
    PACK(nullptr, make_err("Directory.List: " + ec.message()));
    return;
  }
  std::sort(paths.begin(), paths.end());
  auto array = std::make_shared<ArrayValue>();
  for (const auto &path : paths)
    array->elements.push_back(make_path(path));
  auto result = std::make_shared<StructInstance>("Array<Path>");
  result->native_handle = std::static_pointer_cast<void>(array);
  PACK(result, nullptr);
}
// WorkingDirectory() -> (Path path, Err err)
void STRUCTDirectoryWorkingDirectory(const FalconParamEntry *params,
                                     int32_t param_count, FalconResultSlot *out,
                                     int32_t *out_count) {
  (void)params;
  (void)param_count;

  try {
    const std::string directory = Runtime::working_directory();

    pack_results(FunctionResult{make_path(directory), nullptr}, out, 16,
                 out_count);

  } catch (const std::exception &e) {
    pack_results(
        FunctionResult{nullptr, directory_error("WorkingDirectory", e.what())},
        out, 16, out_count);
  }
}

// ScriptDirectory() -> (Path path, Err err)
void STRUCTDirectoryScriptDirectory(SIGNATURE) {
  try {
    const std::string directory = Runtime::script_directory();

    pack_results(FunctionResult{make_path(directory), nullptr}, out, 16, oc);

  } catch (const std::exception &e) {
    pack_results(
        FunctionResult{nullptr, directory_error("ScriptDirectory", e.what())},
        out, 16, oc);
  }
}
// SetWorkingDirectory(path: Path) -> (Err err)
void STRUCTDirectorySetWorkingDirectory(const FalconParamEntry *params,
                                        int32_t param_count,
                                        FalconResultSlot *out,
                                        int32_t *out_count) {
  try {
    auto pm = unpack_params(params, param_count);

    auto path = std::get<std::shared_ptr<StructInstance>>(pm.at("path"));

    if (!path) {
      pack_results(FunctionResult{directory_error("SetWorkingDirectory",
                                                  "path cannot be nil")},
                   out, 16, out_count);
      return;
    }

    const std::string directory =
        std::get<std::string>(path->get_field("_value"));

    Runtime::set_working_directory(directory);

    pack_results(FunctionResult{nullptr}, out, 16, out_count);

  } catch (const std::exception &e) {
    pack_results(
        FunctionResult{directory_error("SetWorkingDirectory", e.what())}, out,
        16, out_count);
  }
}
}
