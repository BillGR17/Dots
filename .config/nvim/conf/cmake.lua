-- ## CMake Workflow ##
-- Commands: :CMakeBuild, :CMakeRun, :CMakeRebuild, :CMakeRebuildRun
-- Keymaps: <leader>cb (build), <leader>cr (build & run),
--          <leader>cc (clean & rebuild), <leader>cR (clean, rebuild & run)

local build_dir = "build"

-- Run a shell command in a bottom terminal split
local function term(cmd)
  vim.cmd("silent! wall") -- save all buffers first
  vim.cmd("botright 15split | terminal " .. cmd)
  vim.cmd("startinsert")
end

-- Guess the executable name from add_executable(...) or project(...)
local function exe_name()
  local f = io.open("CMakeLists.txt", "r")
  if not f then return nil end
  local text = f:read("*a")
  f:close()
  return text:match("add_executable%s*%(%s*([%w_%-%.]+)")
      or text:match("project%s*%(%s*([%w_%-%.]+)")
end

local configure = ("cmake -S . -B %s -DCMAKE_EXPORT_COMPILE_COMMANDS=ON"):format(build_dir)
local build = ("cmake --build %s -j"):format(build_dir)

local function run_cmd()
  local exe = exe_name()
  if not exe then
    vim.notify("Couldn't find executable name in CMakeLists.txt", vim.log.levels.ERROR)
    return nil
  end
  return ("./%s/%s"):format(build_dir, exe)
end

-- Build only
local function cmake_build()
  term(configure .. " && " .. build)
end

-- Build + run
local function cmake_run()
  local run = run_cmd()
  if run then term(configure .. " && " .. build .. " && " .. run) end
end

-- Wipe build folder, reconfigure, rebuild (and optionally run)
local function cmake_rebuild(and_run)
  local cmd = ("rm -rf %s && %s && %s"):format(build_dir, configure, build)
  if and_run then
    local run = run_cmd()
    if not run then return end
    cmd = cmd .. " && " .. run
  end
  term(cmd)
end

vim.api.nvim_create_user_command("CMakeBuild", cmake_build, {})
vim.api.nvim_create_user_command("CMakeRun", cmake_run, {})
vim.api.nvim_create_user_command("CMakeRebuild", function() cmake_rebuild(false) end, {})
vim.api.nvim_create_user_command("CMakeRebuildRun", function() cmake_rebuild(true) end, {})

vim.keymap.set("n", "<leader>cb", cmake_build, { desc = "CMake: build" })
vim.keymap.set("n", "<leader>cr", cmake_run, { desc = "CMake: build & run" })
vim.keymap.set("n", "<leader>cc", function() cmake_rebuild(false) end, { desc = "CMake: clean & rebuild" })
vim.keymap.set("n", "<leader>cR", function() cmake_rebuild(true) end, { desc = "CMake: clean, rebuild & run" })
