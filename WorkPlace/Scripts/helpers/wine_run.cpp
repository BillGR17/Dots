#include <print>
#include <cstdio>
#include <string>
#include <vector>
#include <filesystem>
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <unistd.h>

namespace fs = std::filesystem;

const std::string ROOT_PREFIX_DIR = ".umu";
const std::string PFX_DIR = "pfx";
const std::vector<std::string> WINE_FILETYPES = {".exe", ".msi", ".msu"};

// Helper to convert vector<string> to char* array for execvp
std::vector<char *> to_argv(const std::vector<std::string> &args) {
  std::vector<char *> argv;
  for (const auto &arg : args) {
    argv.push_back(const_cast<char *>(arg.c_str()));
  }
  argv.push_back(nullptr);
  return argv;
}

// Replaces this process with the given command.
[[noreturn]] void run_command(const std::vector<std::string> &args) {
  // Manual join for printing to avoid dependency issues or complex range formatters
  std::print("Running:");
  for (const auto &arg : args) {
    std::print(" {}", arg);
  }
  std::println("");    // Newline
  std::fflush(stdout); // exec would discard anything still buffered

  auto argv = to_argv(args);
  execvp(argv[0], argv.data());
  std::println(stderr, "Error: Failed to exec {}", args[0]);
  std::exit(1);
}

void set_env_vars(const fs::path &wine_prefix) {
  fs::path log_path = wine_prefix.parent_path();

  setenv("WINEPREFIX", wine_prefix.c_str(), 1);
  setenv("DXVK_LOG_PATH", log_path.c_str(), 1);

  // The 0 means a value already set in your shell wins
  setenv("PROTONPATH", "GE-Proton", 0); // remove to use UMU-Proton
  setenv("GAMEID", "umu-default", 0);   // umu-database ID, for game fixes

  std::println("Environment set:\n  WINEPREFIX={}", wine_prefix.string());
}

// Selects an existing prefix, or makes the directory for a new one.
// umu-run populates a new prefix on first launch.
void check_for_prefix(const fs::path &pwd, const fs::path &target_dir) {
  fs::path prefix_in_pwd = pwd / ROOT_PREFIX_DIR / PFX_DIR;
  fs::path prefix_in_target = target_dir / ROOT_PREFIX_DIR / PFX_DIR;

  if (fs::exists(prefix_in_pwd)) {
    std::println("Prefix found in: {}", pwd.string());
    set_env_vars(prefix_in_pwd);
    return;
  }

  if (fs::exists(prefix_in_target)) {
    std::println("Prefix found in: {}", target_dir.string());
    set_env_vars(prefix_in_target);
    return;
  }

  std::println("Creating prefix in: {}", target_dir.string());
  try {
    fs::create_directories(prefix_in_target);
  } catch (const fs::filesystem_error &e) {
    std::println(stderr, "Error creating prefix: {}", e.what());
    std::exit(1);
  }

  set_env_vars(prefix_in_target);
}

bool has_wine_extension(std::string_view filename) {
  std::string lower_name;
  lower_name.reserve(filename.size());
  for (unsigned char c : filename)
    lower_name += std::tolower(c);

  for (const auto &ext : WINE_FILETYPES) {
    if (lower_name.size() >= ext.size() && lower_name.compare(lower_name.size() - ext.size(), ext.size(), ext) == 0) {
      return true;
    }
  }
  return false;
}

int main(int argc, char *argv[]) {
  if (argc < 2) {
    std::string script_name = fs::path(argv[0]).filename().string();
    std::println("A umu-run wrapper to manage prefixes on a per-application basis.");
    std::println("Usage:\n  {} <program.exe> [args...]", script_name);
    return 1;
  }

  std::vector<std::string> args;
  for (int i = 1; i < argc; ++i)
    args.emplace_back(argv[i]);

  std::string first_arg = args[0];
  fs::path pwd = fs::current_path();

  if (has_wine_extension(first_arg)) {
    fs::path target_path = fs::absolute(first_arg);
    if (!fs::exists(target_path)) {
      std::println(stderr, "Error: File not found: {}", first_arg);
      return 1;
    }

    check_for_prefix(pwd, target_path.parent_path());

    std::string extension = target_path.extension().string();
    std::ranges::transform(extension, extension.begin(), [](unsigned char c) { return std::tolower(c); });

    std::vector<std::string> umu_args = {"umu-run"};
    // MSI packages are installed through msiexec
    if (extension == ".msi")
      umu_args.insert(umu_args.end(), {"msiexec", "/i"});

    umu_args.push_back(target_path.string());
    umu_args.insert(umu_args.end(), args.begin() + 1, args.end());

    run_command(umu_args);
  } else {
    check_for_prefix(pwd, pwd);
    args.insert(args.begin(), "umu-run");
    run_command(args);
  }
}
