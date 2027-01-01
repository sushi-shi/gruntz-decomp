# The file list of a lane (`gruntz lane new`), for the hooks. They run outside
# the dev shell too, so this is sh without python. Sourced from the top of the
# worktree; gruntz.lane.strays is the same rule.

# Is this worktree a lane? Sets `lane` and `pending`.
in_lane() {
    [ -f .lane/name ] && [ -f .lane/files.txt ] || return 1
    lane=$(cat .lane/name)
    pending="config/reviews/pending/$lane."
}

# Of the paths on stdin, those the lane does not own.
lane_strays() {
    while IFS= read -r path; do
        [ -n "$path" ] || continue
        case "$path" in "$pending"*) continue ;; esac
        grep -qxF -e "$path" .lane/files.txt && continue
        [ -f .lane/allowed.txt ] && cut -f1 .lane/allowed.txt | grep -qxF -e "$path" && continue
        printf '%s\n' "$path"
    done
}

# Of the paths on stdin, those no worktree may track.
never_tracked() {
    grep -E '^(build|\.lane)(/|$)' || true
}
