package hu.aidgames.aidengine.testbed
import android.app.Activity
import android.content.Intent
import android.os.Bundle
import android.widget.Button
class MainActivity : Activity() {
 override fun onCreate(savedInstanceState: Bundle?) {
  super.onCreate(savedInstanceState)
  requestedOrientation = android.content.pm.ActivityInfo.SCREEN_ORIENTATION_PORTRAIT
  window.setFlags(android.view.WindowManager.LayoutParams.FLAG_FULLSCREEN, android.view.WindowManager.LayoutParams.FLAG_FULLSCREEN)
  setContentView(R.layout.activity_main)
  findViewById<Button>(R.id.menu_play).setOnClickListener { startActivity(Intent(this, GameActivity::class.java)) }
  findViewById<Button>(R.id.menu_new_game).visibility = android.view.View.GONE
 }
}
