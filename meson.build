project('MCVHost', 'c',
  version: '1.0.0',
  default_options: ['c_std=gnu18', 'warning_level=3']
)

# Include directories
incdir = include_directories('include')

# Source files
src_files = files(
  'src/main.c',
  'src/utility.c',
  'src/mc.c',
  'src/network.c',
  'src/thread.c'
)

# Executable
executable('myproject',
  sources: src_files,
  include_directories: incdir,
  install: true
)
