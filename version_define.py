# Injecte la version (custom_version de platformio.ini) dans le code : TAGTINKER_VERSION.
Import("env")

version = env.GetProjectOption("custom_version")
env.Append(CPPDEFINES=[("TAGTINKER_VERSION", env.StringifyMacro(version))])
