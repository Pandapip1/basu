# next-macos tooling and status
Worktree: ~/Projects/forks/MangoHud/.worktrees/next-macos (branch next-macos)
basu fork: ~/Projects/forks/basu, branch darwin from pinned 315664a (mirror github.com/emersion/basu; sr.ht is the canonical remote, reachable by curl but not by clone from the agent shell)
Job: basu-build.sh SRC BUILDDIR, run as: cd ~/Projects/forks/basu && ~/Projects/fpgacc-work/tools/maclock sh ~/Projects/forks/mh-next-macos-tools/basu-build.sh "$PWD" "$PWD/build"
Log: basu-build.log (this dir)
## On each outcome
- Configure fails: read the first meson error, fix in meson.build/missing.h (one commit per portability topic, each upstreamable).
- Compile errors: expected topics, one commit each: ppoll (io-util.c, sd-bus.c) via poll/kevent shim behind one function; struct ucred and getpeercred via LOCAL_PEERCRED/LOCAL_PEERPID (socket-util.c already has a FreeBSD xucred branch, bus-socket.c cmcred); SOCK_CLOEXEC/MSG_CMSG_CLOEXEC/accept4 fallbacks; memfd-util (compile out, fds only, bus uses it only for large messages); /proc readers (process-util.h, bus-creds.c) -> proc_pidinfo; boot_id (sd-id128.c) -> kern.bootsessionuuid sysctl; CLOCK_BOOTTIME -> CLOCK_MONOTONIC.
- Builds clean: add a test that makes two sd-bus peers over socketpair, sends a message with an fd, checks pid creds (tests/ dir + CI step in the fork as its own commit before the fixes), prove it fails at the parent, then switch next-macos subprojects/basu.wrap to the fork (patch file or revision) and run dbus-daemon from Nix with the server's open_user_bus.
- Then: meson and launcher commits in next-macos (Q8), then dbus session bus activation via a launchd agent.
- Never edit the legacy `macos` branch. Darwin stats interfaces come from its agent via the coordinator.
