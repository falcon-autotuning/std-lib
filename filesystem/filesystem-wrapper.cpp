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
static SI make_nil_err() { return nullptr; }
void pack_error(const std::string &op, const std::error_code &ec,
                FalconResultSlot *out, int32_t *oc) {
  pack_results(
      FunctionResult{ec ? make_err("Directory." + op + ": " + ec.message())
                        : SI{}},
      out, 16, oc);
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
  pack_results(
      FunctionResult{ec ? make_err("File." + op + ": " + ec.message()) : SI{}},
      out, 16, oc);
}
std::string path_arg(const FalconParamEntry *p, int32_t pc, const char *name) {
  auto pm = unpack_params(p, pc);
  auto path = std::get<SI>(pm.at(name));
  return std::get<std::string>(path->get_field("_value"));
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
  PACK(ec ? SI{} : make_path(value),
       ec ? make_err("Path.Absolute: " + ec.message()) : SI{});
}
void STRUCTPathExists(SIGNATURE) {
  std::error_code ec;
  bool value = fs::exists(path_arg(p, pc, "this"), ec);
  PACK(value, ec ? make_err("Path.Exists: " + ec.message()) : SI{});
}
void STRUCTPathIsFile(SIGNATURE) {
  std::error_code ec;
  bool value = fs::is_regular_file(path_arg(p, pc, "this"), ec);
  PACK(value, ec ? make_err("Path.IsFile: " + ec.message()) : SI{});
}
void STRUCTPathIsDirectory(SIGNATURE) {
  std::error_code ec;
  bool value = fs::is_directory(path_arg(p, pc, "this"), ec);
  PACK(value, ec ? make_err("Path.IsDirectory: " + ec.message()) : SI{});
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
  PACK(content, SI{});
}
void STRUCTFileWriteText(SIGNATURE) {
  auto path = path_arg(p, pc, "path");
  auto content = string_arg(p, pc, "content");
  if (content.size() >
      static_cast<size_t>(std::numeric_limits<std::streamsize>::max())) {
    PACK(make_err("File.WriteText: content too large"));
    return;
  }
  std::ofstream file(path, std::ios::binary | std::ios::trunc);
  if (!file) {
    PACK(make_err("File.WriteText: cannot open " + path));
    return;
  }
  file.write(content.data(), static_cast<std::streamsize>(content.size()));
  file.close();
  PACK(file ? SI{} : make_err("File.WriteText: write failed: " + path));
}
void STRUCTFileAppendText(SIGNATURE) {
  auto path = path_arg(p, pc, "path");
  auto content = string_arg(p, pc, "content");
  if (content.size() >
      static_cast<size_t>(std::numeric_limits<std::streamsize>::max())) {
    PACK(make_err("File.AppendText: content too large"));
    return;
  }
  std::ofstream file(path, std::ios::binary | std::ios::app);
  if (!file) {
    PACK(make_err("File.AppendText: cannot open " + path));
    return;
  }
  file.write(content.data(), static_cast<std::streamsize>(content.size()));
  file.close();
  PACK(file ? SI{} : make_err("File.AppendText: write failed: " + path));
}
void STRUCTFileReadBytes(SIGNATURE) {
  auto path = path_arg(p, pc, "path");
  std::ifstream file(path, std::ios::binary);
  if (!file) {
    PACK(SI{}, make_err("File.ReadBytes: cannot open " + path));
    return;
  }
  auto array = std::make_shared<ArrayValue>();
  char ch;
  while (file.get(ch))
    array->elements.push_back(
        static_cast<int64_t>(static_cast<unsigned char>(ch)));
  if (file.bad()) {
    PACK(SI{}, make_err("File.ReadBytes: read failed: " + path));
    return;
  }
  auto result = std::make_shared<StructInstance>("Array<int>");
  result->native_handle = std::static_pointer_cast<void>(array);
  PACK(result, SI{});
}
void STRUCTFileWriteBytes(SIGNATURE) {
  auto path = path_arg(p, pc, "path");
  auto array = get_opaque<ArrayValue>(p, pc, "bytes");
  std::vector<char> bytes;
  bytes.reserve(array->elements.size());
  for (const auto &element : array->elements) {
    int64_t value = std::get<int64_t>(element);
    if (value < 0 || value > 255) {
      PACK(make_err("File.WriteBytes: byte outside [0,255]"));
      return;
    }
    bytes.push_back(static_cast<char>(static_cast<unsigned char>(value)));
  }
  if (bytes.size() >
      static_cast<size_t>(std::numeric_limits<std::streamsize>::max())) {
    PACK(make_err("File.WriteBytes: data too large"));
    return;
  }
  std::ofstream file(path, std::ios::binary | std::ios::trunc);
  if (!file) {
    PACK(make_err("File.WriteBytes: cannot open " + path));
    return;
  }
  file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
  file.close();
  PACK(file ? SI{} : make_err("File.WriteBytes: write failed: " + path));
}
void STRUCTFileRemove(SIGNATURE) {
  auto path = path_arg(p, pc, "path");
  std::error_code ec;
  auto status = fs::symlink_status(path, ec);
  if (ec) {
    error_result("Remove", ec, out, oc);
    return;
  }
  if (fs::is_directory(status)) {
    PACK(make_err("File.Remove: path is a directory"));
    return;
  }
  bool removed = fs::remove(path, ec);
  if (ec) {
    error_result("Remove", ec, out, oc);
    return;
  }
  PACK(removed ? SI{} : make_err("File.Remove: file not found: " + path));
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
    PACK(SI{}, make_err("Directory.List: " + ec.message()));
    return;
  }
  std::vector<fs::path> paths;
  for (; it != end; it.increment(ec)) {
    if (ec)
      break;
    paths.push_back(it->path());
  }
  if (ec) {
    PACK(SI{}, make_err("Directory.List: " + ec.message()));
    return;
  }
  std::sort(paths.begin(), paths.end());
  auto array = std::make_shared<ArrayValue>();
  for (const auto &path : paths)
    array->elements.push_back(make_path(path));
  auto result = std::make_shared<StructInstance>("Array<Path>");
  result->native_handle = std::static_pointer_cast<void>(array);
  PACK(result, SI{});
}
// WorkingDirectory() -> (Path path, Err err)
void STRUCTDirectoryWorkingDirectory(const FalconParamEntry *params,
                                     int32_t param_count, FalconResultSlot *out,
                                     int32_t *out_count) {
  (void)params;
  (void)param_count;

  try {
    const std::string directory = Runtime::working_directory();

    pack_results(FunctionResult{make_path(directory), make_nil_err()}, out, 16,
                 out_count);

  } catch (const std::exception &e) {
    pack_results(
        FunctionResult{nullptr, directory_error("WorkingDirectory", e.what())},
        out, 16, out_count);
  }
}

// ScriptDirectory() -> (Path path, Err err)
void STRUCTDirectoryScriptDirectory(const FalconParamEntry *params,
                                    int32_t param_count, FalconResultSlot *out,
                                    int32_t *out_count) {
  (void)params;
  (void)param_count;

  try {
    const std::string directory = Runtime::script_directory();

    pack_results(FunctionResult{make_path(directory), make_nil_err()}, out, 16,
                 out_count);

  } catch (const std::exception &e) {
    pack_results(
        FunctionResult{nullptr, directory_error("ScriptDirectory", e.what())},
        out, 16, out_count);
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

    pack_results(FunctionResult{make_nil_err()}, out, 16, out_count);

  } catch (const std::exception &e) {
    pack_results(
        FunctionResult{directory_error("SetWorkingDirectory", e.what())}, out,
        16, out_count);
  }
}
}
