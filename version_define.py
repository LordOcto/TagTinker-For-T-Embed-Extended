# Injects the version (custom_version from platformio.ini) into the code: TAGTINKER_VERSION.
Import("env")

version = env.GetProjectOption("custom_version")
env.Append(CPPDEFINES=[("TAGTINKER_VERSION", env.StringifyMacro(version))])
