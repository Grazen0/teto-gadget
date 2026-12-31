Import("env", "projenv")


def strip_std(flags):
    return [
        strip_std(f) if not isinstance(f, str) and hasattr(f, "__iter__") else f
        for f in flags
        if not isinstance(f, str) or not f.startswith("-std=gnu++")
    ]


# The Arduino framework appends -std=gnu++2a/-std=gnu++26 (nested in a list)
# after build_flags, and build_unflags can't remove them: strip them and set ours.
# src/ compiles with projenv (a clone of env); libraries and the framework use env
for e in (env, projenv):
    e.Replace(CXXFLAGS=strip_std(e["CXXFLAGS"]))
    e.Append(CXXFLAGS=["-std=gnu++23"])
