def can_build(env, platform):
    return platform in ("windows", "linuxbsd") and env["target"] == "template_release"


def configure(env):
    pass
