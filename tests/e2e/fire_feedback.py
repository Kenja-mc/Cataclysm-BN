from helpers import arena


def _turn_counter(game):
    result = game.lua("out(gapi.current_turn():to_turn())")
    return int(result[0])


def _recent_messages(game):
    result = game.lua("local t=gapi.get_messages(20); local s='' "
                      "for i,v in ipairs(t) do s=s..v.text..' ' end out(s)")
    return result[0] if result else ""


def test_fire_feedback_no_ranged_weapon(game):
    assert game.lua("local a=gapi.get_avatar() "
                    "a:clear_bionics() a:clear_mutations() a:clear_morale() a:drop_all_items() "
                    "out('ok')") == ["ok"]
    try:
        arena(game)
        before_turn = _turn_counter(game)
        game.keys("f", delay=1.0)
        screen = game.screen()
        joined = " ".join(screen.splitlines())
        assert ("You have no ranged weapon wielded." in _recent_messages(game)
                or "You have no ranged weapon wielded." in joined), screen
        after_turn = _turn_counter(game)
        assert before_turn == after_turn, (
            f"turn advanced: {before_turn} -> {after_turn}\n{screen}"
        )
    finally:
        assert game.lua("gapi.get_avatar():set_mutation(MutationBranchId.new('DEBUG_STORAGE')) "
                        "out('ok')") == ["ok"]


def _log_lines(game):
    return game.lua("local t=gapi.get_messages(20) for i,v in ipairs(t) do out(v.text) end")


def test_alternating_messages_collapse(game):
    add = "for _,line in ipairs({%s}) do gapi.add_msg(line) end out('ok')"
    pair = "'e2e first line','e2e second line'"
    assert game.lua(add % ",".join([pair] * 3)) == ["ok"]
    shown = [line for line in _log_lines(game) if "e2e" in line]
    assert shown == ["e2e first line x 3", "e2e second line x 3"], shown
    assert game.lua(add % "'e2e second line','e2e third line'") == ["ok"]
    shown = [line for line in _log_lines(game) if "e2e" in line]
    assert shown == ["e2e first line x 3", "e2e second line x 4", "e2e third line"], shown


TESTS = [test_fire_feedback_no_ranged_weapon, test_alternating_messages_collapse]
