import unittest
from diagnostics import console_summary, error_summary
from evidence import classify

BANNER = "Godot Engine v4.7.2.stable.steam.ed1daf0bf - https://godotengine.org\n"
FONT = ('ERROR: Condition "p_image.is_null() || p_image->is_empty()" is true.\n'
        '   at: _texture_2d_update (servers/rendering/renderer_rd/storage_rd/texture_storage.cpp:1617)\n')

class DiagnosticTests(unittest.TestCase):
    def test_known_only_pass_is_distinct_and_keeps_occurrence_counts(self):
        text = BANNER + FONT * 400 + "PASS\n"
        diagnostics = error_summary(text)
        self.assertEqual(diagnostics["known_engine"][0]["count"], 400)
        self.assertEqual(diagnostics["unclassified"], [])
        status, reasons = classify({"completion": "PASS"}, 0, text)
        self.assertEqual(status, "passed_with_known_issues")
        self.assertEqual(reasons, [])
        report = console_summary(dict(id="probe", status=status, reasons=reasons, diagnostics=diagnostics, log="raw.log"))
        self.assertIn("godot-font-atlas x400", report)
        self.assertNotIn("p_image", report)
        self.assertIn("PASSED (KNOWN ISSUES)", report)
        self.assertIn("raw.log", report)

    def test_official_editor_requires_same_revision_and_callsite(self):
        banner = BANNER.replace("steam", "official")
        for text, expected in ((banner + FONT, "passed_with_known_issues"),
                               (banner.replace("ed1daf0bf", "different") + FONT, "failed"),
                               (banner + FONT.replace(":1617)", ":9999)"), "failed"),
                               (banner.replace("official", "custom") + FONT, "failed")):
            self.assertEqual(classify({"completion": "^PASS$"}, 0, text + "PASS\n")[0], expected)

    def test_changed_version_callsite_or_missing_context_stays_unclassified(self):
        for text in (FONT, BANNER.replace("4.7.2", "4.8") + FONT,
                     BANNER.replace("ed1daf0bf", "different") + FONT,
                     BANNER.replace("steam.ed1daf0bf", "custom.different") + FONT,
                     BANNER.replace("ed1daf0bf", "ed1daf0bf-custom") + FONT,
                     BANNER + FONT.replace(":1617)", ":9999)"),
                     BANNER + FONT.replace("_texture_2d_update (", "application_upload ("),
                     BANNER + FONT.splitlines()[0]):
            self.assertEqual(error_summary(text)["known_engine"], [])
            self.assertTrue(error_summary(text)["unclassified"])
            self.assertEqual(classify({"completion": "^PASS$"}, 0, text + "\nPASS\n")[0], "failed")

    def test_dummy_mesh_accepts_only_observed_callsite(self):
        diagnostic = ('ERROR: Parameter "m" is null.\n'
                      ' at: mesh_get_surface_count (servers/rendering/dummy/storage/mesh_storage.h:151)\n')
        self.assertEqual(classify({"completion": "^PASS$"}, 0, BANNER + diagnostic + "PASS\n")[0],
                         "passed_with_known_issues")
        for changed in (diagnostic.replace("mesh_get_surface_count", "mesh_unseen_new_callsite"),
                        diagnostic.replace(":151)", ":9999)")):
            self.assertEqual(classify({"completion": "^PASS$"}, 0, BANNER + changed + "PASS\n")[0], "failed")

    def test_second_engine_banner_cannot_borrow_first_build_identity(self):
        text = BANNER + FONT + BANNER.replace("ed1daf0bf", "different") + FONT + "PASS\n"
        self.assertEqual(error_summary(text)["known_engine"][0]["count"], 1)
        self.assertEqual(len(error_summary(text)["unclassified"]), 1)
        self.assertEqual(classify({"completion": "^PASS$"}, 0, text)[0], "failed")

    def test_known_issues_cannot_hide_failed_process_or_evidence(self):
        spec = {"completion": "^PASS$"}
        for code, suffix in [(1, "PASS\n"), ("timeout", "PASS\n"),
                             (0, ""), (0, "SCRIPT ERROR: Assertion failed.\nPASS\n"),
                             (0, "ERROR: generic RID leak\nPASS\n")]:
            self.assertEqual(classify(spec, code, BANNER + FONT + suffix)[0], "failed")
        self.assertEqual(classify(dict(spec, observations=1), 0,
                         BANNER + FONT + 'QA_PROBE {"case":"a","bug":true}\nPASS\n')[0], "failed")
        self.assertEqual(classify(spec, 77, BANNER + FONT + "QA_INCOMPLETE: unavailable\n")[0], "incomplete")

    def test_unexpected_errors_are_prominent_and_not_hidden_by_known_ones(self):
        text = BANNER + FONT + "SCRIPT ERROR: new bug\n" * 2
        diagnostics = error_summary(text)
        row = dict(id="mixed", status="failed", diagnostics=diagnostics,
                   reasons=["expected completion marker missing"])
        summary = console_summary(row)
        self.assertLess(summary.index("new bug"), summary.index("deferred"))
        self.assertIn("x2", summary)
        self.assertIn("completion marker missing", summary)

    def test_no_diagnostics_or_prerequisite_failure(self):
        self.assertEqual(console_summary(dict(id="ok", status="passed")), "ok: PASSED")
        self.assertIn("missing compiler", console_summary(dict(id="build", status="incomplete", reasons=["missing compiler"])))

    def test_godot_warnings_cannot_hide_behind_completion_marker(self):
        warning = "WARNING: Ellipsis must be exactly one character long (3 characters given).\n"
        output = BANNER + warning + "   at: set_ellipsis_char (scene/gui/label.cpp:1310)\nPASS\n"
        self.assertEqual(error_summary(output)["unclassified"], [{"message":warning.strip(),"count":1}])
        self.assertEqual(classify({"completion":"^PASS$"},0,output)[0],"failed")

    def test_configured_thread_notice_requires_pinned_callsite(self):
        text = (BANNER + "WARNING: The separate rendering thread feature is experimental. Feel free to try it since it will eventually become a stable feature.\n"
                "However, bear in mind that at the moment it can lead to project crashes or instability.\n"
                "So, unless you want to test the engine, set the project setting to Safe.\n"
                "   at: setup2 (main/main.cpp:3518)\nPASS\n")
        self.assertEqual(classify({"completion":"^PASS$"},0,text)[0],"passed_with_known_issues")
        self.assertEqual(classify({"completion":"^PASS$"},0,text.replace(":3518)",":9999)"))[0],"failed")

    def test_shutdown_object_pair_requires_same_process_rd_baseline(self):
        notice = ("WARNING: The separate rendering thread feature is experimental. Feel free to try it since it will eventually become a stable feature.\n"
                  " at: setup2 (main/main.cpp:3518)\n")
        finalize = ("ERROR: This function (finalize) can only be called from the render thread.\n"
                    " at: finalize (servers/rendering/rendering_device.cpp:8862)\n")
        leaked = ("WARNING: 2 ObjectDB instances were leaked at exit (run with `--verbose` for details).\n"
                  " at: cleanup (core/object/object.cpp:2536)\n")
        prefix = BANNER + "D3D12 12_0 - Forward+ - Using Device #0: test\n" + notice + finalize
        self.assertEqual(error_summary(prefix + leaked)["unclassified"], [])
        self.assertEqual(error_summary(prefix.replace("D3D12 12_0", "Vulkan 1.4.351") + leaked)["unclassified"], [])
        for text in (BANNER + leaked, prefix.replace("D3D12 ", "OpenGL ") + leaked,
                     prefix.replace(finalize, "") + leaked, prefix.replace(notice, "") + leaked,
                     prefix + BANNER + leaked, prefix + leaked * 2,
                     prefix + leaked.replace("2 ObjectDB", "3 ObjectDB"),
                     prefix + leaked.replace(":2536)", ":9999)")):
            self.assertTrue(error_summary(text)["unclassified"], text)

if __name__ == "__main__":
    unittest.main()
