Import("env")

my_flags = env.ParseFlags(env['BUILD_FLAGS'])
defines = {k: v for (k, v) in my_flags.get("CPPDEFINES")}
# print(defines)

VER_NUM = defines.get("VERSION")
VER = "v" + str(VER_NUM)
FW_VER = (VER + "h") if "HORI" in defines else VER
BAUD = env.GetProjectOption("monitor_speed")
my_define = [
  ("FW_VER", "\\\"" + FW_VER + "\\\""),
  ("BAUD", BAUD)
]
# print(my_define)
TEMP_SENS = "HDC1080"
NEW_ROTARY = "_nr" if "NEW_ROTARY" in defines else ""
GET_BOARD = defines.get("BOARD")

env.Append(CPPDEFINES = my_define)
env.Replace(PROGNAME = "climatectl_%s_%s_%s_%s%s" % (defines.get("MAX_TEMP"), GET_BOARD, TEMP_SENS, FW_VER, NEW_ROTARY))
print(env["PROGNAME"])
