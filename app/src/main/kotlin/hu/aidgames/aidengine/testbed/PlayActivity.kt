package hu.aidgames.aidengine.testbed

import android.app.Activity
import android.app.AlertDialog
import android.content.Intent
import android.os.Bundle
import android.view.Gravity
import android.view.View
import android.widget.Button
import android.widget.GridLayout
import android.widget.LinearLayout
import android.widget.TextView
import java.io.File

/** Card-based game library. Editor projects appear here after being saved or imported. */
class PlayActivity : Activity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        requestedOrientation = android.content.pm.ActivityInfo.SCREEN_ORIENTATION_PORTRAIT
        window.setFlags(android.view.WindowManager.LayoutParams.FLAG_FULLSCREEN, android.view.WindowManager.LayoutParams.FLAG_FULLSCREEN)
        window.decorView.systemUiVisibility = (View.SYSTEM_UI_FLAG_FULLSCREEN or View.SYSTEM_UI_FLAG_HIDE_NAVIGATION or View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY or View.SYSTEM_UI_FLAG_LAYOUT_STABLE)
        setContentView(R.layout.activity_play)
        val grid = findViewById<GridLayout>(R.id.game_list)
        addCard(grid, "BUNKER ASSAULT", "DEMO CAMPAIGN", "Built-in game", null, true)
        val dir = File(filesDir, "levels")
        val custom = dir.listFiles()?.filter { it.isFile && it.extension.equals("json", true) && !it.name.startsWith("__") }?.sortedBy { it.name } ?: emptyList()
        custom.forEach { file ->
            try {
                val json = org.json.JSONObject(file.readText())
                if (json.optInt("schemaVersion") == 1 && json.optJSONArray("objects") != null) {
                    addCard(grid, json.optString("name", file.nameWithoutExtension), "CUSTOM LEVEL", file.nameWithoutExtension, file.absolutePath, false)
                }
            } catch (_: Exception) { }
        }
        if (custom.isEmpty()) {
            val hint = TextView(this).apply { text = "No custom projects yet. Create a level in the editor or import an .sx project."; setTextColor(0xFF9AA6B1.toInt()); textSize = 13f; setPadding(16, 24, 16, 24) }
            val lp = GridLayout.LayoutParams().apply { width = 0; height = GridLayout.LayoutParams.WRAP_CONTENT; columnSpec = GridLayout.spec(0, 2, 1f) }
            grid.addView(hint, lp)
        }
        findViewById<Button>(R.id.play_back).setOnClickListener { finish() }
    }

    private fun addCard(parent: GridLayout, title: String, category: String, subtitle: String, path: String?, demo: Boolean) {
        val card = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER_VERTICAL
            setPadding(14, 12, 14, 10)
            setBackgroundColor(if (demo) 0xFF3B4650.toInt() else 0xFF29343D.toInt())
        }
        val content = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            isClickable = true
            isFocusable = true
            setOnClickListener {
                val intent = Intent(this@PlayActivity, GameActivity::class.java)
                if (!path.isNullOrBlank()) intent.putExtra("custom_level_path", path)
                startActivity(intent)
            }
        }
        val tag = TextView(this).apply { text = category; textSize = 9f; setTextColor(0xFFE5C77D.toInt()) }
        val name = TextView(this).apply { text = title; textSize = 17f; maxLines = 2; setTextColor(0xFFFFF1C7.toInt()); setPadding(0, 5, 0, 5) }
        val desc = TextView(this).apply { text = subtitle; textSize = 10f; setTextColor(0xFFADB8C1.toInt()) }
        content.addView(tag); content.addView(name); content.addView(desc)
        card.addView(content, LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, 0, 1f))

        // Built-in demo is protected. Only user-created/imported level JSON files can be deleted.
        if (!demo && !path.isNullOrBlank()) {
            val actions = LinearLayout(this).apply {
                orientation = LinearLayout.HORIZONTAL
                gravity = Gravity.END or Gravity.CENTER_VERTICAL
                setPadding(0, 8, 0, 0)
            }
            val delete = Button(this).apply {
                text = "DELETE"
                textSize = 10f
                minHeight = 34
                minimumHeight = 34
                setPadding(16, 0, 16, 0)
                setBackgroundTintList(android.content.res.ColorStateList.valueOf(0xFF783D35.toInt()))
                setTextColor(0xFFFFF1E8.toInt())
                setOnClickListener { confirmDeleteLevel(title, path) }
            }
            actions.addView(delete)
            card.addView(actions)
        }

        val lp = GridLayout.LayoutParams().apply {
            width = 0
            height = 132
            columnSpec = GridLayout.spec(GridLayout.UNDEFINED, 1f)
            setMargins(5, 5, 5, 5)
        }
        parent.addView(card, lp)
    }

    private fun confirmDeleteLevel(title: String, path: String) {
        AlertDialog.Builder(this)
            .setTitle("Delete level?")
            .setMessage("Are you sure you want to permanently delete '$title'? This removes the saved level from this device. Shared texture files are kept because another level may use them.")
            .setNegativeButton("CANCEL", null)
            .setPositiveButton("DELETE") { _, _ -> deleteLevelFile(path) }
            .show()
    }

    private fun deleteLevelFile(path: String) {
        val levelsDir = File(filesDir, "levels").canonicalFile
        val target = try { File(path).canonicalFile } catch (_: Exception) { return }
        // Prevent deleting files outside the custom-level directory or built-in assets.
        if (target.parentFile != levelsDir || target.extension.lowercase() != "json" || target.name.startsWith("__")) {
            android.widget.Toast.makeText(this, "This level cannot be deleted.", android.widget.Toast.LENGTH_LONG).show()
            return
        }
        if (!target.exists() || !target.isFile) {
            android.widget.Toast.makeText(this, "Level file was not found.", android.widget.Toast.LENGTH_LONG).show()
            recreate()
            return
        }
        if (target.delete()) {
            android.widget.Toast.makeText(this, "Level deleted.", android.widget.Toast.LENGTH_SHORT).show()
            recreate()
        } else {
            android.widget.Toast.makeText(this, "Could not delete level.", android.widget.Toast.LENGTH_LONG).show()
        }
    }

}
