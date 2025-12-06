package com.udea.matrixcontrol

import android.graphics.Color
import android.os.Bundle
import android.util.Log
import android.view.MotionEvent
import android.view.View
import android.widget.*
import androidx.appcompat.app.AppCompatActivity
import okhttp3.*
import org.json.JSONObject

class MainActivity : AppCompatActivity() {

    // Configuración
    companion object {
        const val MATRIX_WIDTH = 32
        const val MATRIX_HEIGHT = 8
        const val TAG = "MatrixControl"
    }

    // WebSocket
    private var webSocket: WebSocket? = null
    private val client = OkHttpClient()

    // UI
    private lateinit var gridLayout: GridLayout
    private lateinit var btnConnect: Button
    private lateinit var btnClear: Button
    private lateinit var btnBlink: Button
    private lateinit var btnWave: Button
    private lateinit var btnRain: Button
    private lateinit var etIpAddress: EditText
    private lateinit var tvStatus: TextView

    // Estado
    private val matrixState = Array(MATRIX_HEIGHT) { BooleanArray(MATRIX_WIDTH) }
    private val buttons = Array(MATRIX_HEIGHT) { arrayOfNulls<Button>(MATRIX_WIDTH) }
    private var isDrawing = false
    private var drawState = false

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        // Ocultar ActionBar para ganar espacio
        supportActionBar?.hide()

        setContentView(R.layout.activity_main)

        initViews()
        setupGrid()
        setupButtons()
    }

    private fun initViews() {
        gridLayout = findViewById(R.id.gridLayout)
        btnConnect = findViewById(R.id.btnConnect)
        btnClear = findViewById(R.id.btnClear)
        btnBlink = findViewById(R.id.btnBlink)
        btnWave = findViewById(R.id.btnWave)
        btnRain = findViewById(R.id.btnRain)
        etIpAddress = findViewById(R.id.etIpAddress)
        tvStatus = findViewById(R.id.tvStatus)

        // Configurar grid
        gridLayout.columnCount = MATRIX_WIDTH
        gridLayout.rowCount = MATRIX_HEIGHT
    }

    private fun setupGrid() {
        // Esperar a que el layout esté listo para obtener tamaño real
        gridLayout.post {
            val availableWidth = gridLayout.width - 20
            val availableHeight = gridLayout.height - 20

            // Calcular tamaño de cada LED (el que sea más pequeño)
            val ledSize = minOf(
                availableWidth / MATRIX_WIDTH,
                availableHeight / MATRIX_HEIGHT
            )

            Log.d(TAG, "Tamaño LED: $ledSize px | Grid: ${availableWidth}x${availableHeight}")

            // Crear botones 32x8
            for (y in 0 until MATRIX_HEIGHT) {
                for (x in 0 until MATRIX_WIDTH) {
                    val btn = Button(this).apply {
                        layoutParams = GridLayout.LayoutParams().apply {
                            width = ledSize
                            height = ledSize
                            columnSpec = GridLayout.spec(x)
                            rowSpec = GridLayout.spec(y)
                            setMargins(1, 1, 1, 1)
                        }

                        setBackgroundColor(Color.DKGRAY)
                        text = ""
                        textSize = 0f
                        tag = Pair(x, y)
                        setPadding(0, 0, 0, 0)
                        minWidth = 0
                        minHeight = 0
                        minimumWidth = 0
                        minimumHeight = 0

                        // Touch para dibujo continuo mejorado
                        setOnTouchListener { v, event ->
                            when (event.action) {
                                MotionEvent.ACTION_DOWN -> {
                                    isDrawing = true
                                    drawState = !matrixState[y][x]
                                    togglePixel(x, y)
                                    v.parent.requestDisallowInterceptTouchEvent(true)
                                    true
                                }
                                MotionEvent.ACTION_MOVE -> {
                                    if (isDrawing) {
                                        // Convertir coordenadas de pantalla a vista
                                        val location = IntArray(2)
                                        gridLayout.getLocationOnScreen(location)

                                        val touchX = event.rawX.toInt() - location[0]
                                        val touchY = event.rawY.toInt() - location[1]

                                        // Encontrar botón bajo el dedo
                                        for (i in 0 until gridLayout.childCount) {
                                            val child = gridLayout.getChildAt(i)
                                            if (child.tag is Pair<*, *>) {
                                                val childLocation = IntArray(2)
                                                child.getLocationInWindow(childLocation)
                                                gridLayout.getLocationInWindow(location)

                                                val relativeX = childLocation[0] - location[0]
                                                val relativeY = childLocation[1] - location[1]

                                                if (touchX >= relativeX && touchX < relativeX + child.width &&
                                                    touchY >= relativeY && touchY < relativeY + child.height) {

                                                    val (newX, newY) = child.tag as Pair<Int, Int>
                                                    if (matrixState[newY][newX] != drawState) {
                                                        togglePixel(newX, newY)
                                                    }
                                                    break
                                                }
                                            }
                                        }
                                    }
                                    true
                                }
                                MotionEvent.ACTION_UP, MotionEvent.ACTION_CANCEL -> {
                                    isDrawing = false
                                    v.parent.requestDisallowInterceptTouchEvent(false)
                                    true
                                }
                                else -> false
                            }
                        }
                    }

                    buttons[y][x] = btn
                    gridLayout.addView(btn)
                }
            }
        }
    }

    private fun setupButtons() {
        btnConnect.setOnClickListener {
            val ip = etIpAddress.text.toString().trim()
            if (ip.isEmpty()) {
                Toast.makeText(this, "Ingresa la IP del ESP32", Toast.LENGTH_SHORT).show()
                return@setOnClickListener
            }

            // Guardar IP para próxima vez
            getSharedPreferences("matrix_prefs", MODE_PRIVATE).edit()
                .putString("last_ip", ip)
                .apply()

            connectWebSocket(ip)
        }

        // Cargar última IP usada
        val lastIp = getSharedPreferences("matrix_prefs", MODE_PRIVATE)
            .getString("last_ip", "")
        if (!lastIp.isNullOrEmpty()) {
            etIpAddress.setText(lastIp)
        }

        btnClear.setOnClickListener {
            clearMatrix()
        }

        btnBlink.setOnClickListener {
            sendAnimation("blink")
        }

        btnWave.setOnClickListener {
            sendAnimation("wave")
        }

        btnRain.setOnClickListener {
            sendAnimation("rain")
        }
    }

    private fun connectWebSocket(ip: String) {
        val url = "ws://$ip:81"
        val request = Request.Builder().url(url).build()

        webSocket = client.newWebSocket(request, object : WebSocketListener() {
            override fun onOpen(webSocket: WebSocket, response: Response) {
                runOnUiThread {
                    tvStatus.text = "●"
                    tvStatus.setTextColor(Color.GREEN)
                    btnConnect.isEnabled = false
                    Toast.makeText(this@MainActivity, "✓ Conectado", Toast.LENGTH_SHORT).show()
                }
                Log.d(TAG, "WebSocket conectado")
            }

            override fun onMessage(webSocket: WebSocket, text: String) {
                Log.d(TAG, "Mensaje recibido: $text")
            }

            override fun onFailure(webSocket: WebSocket, t: Throwable, response: Response?) {
                runOnUiThread {
                    tvStatus.text = "●"
                    tvStatus.setTextColor(Color.RED)
                    btnConnect.isEnabled = true
                    Toast.makeText(this@MainActivity, "✗ Error: ${t.message}", Toast.LENGTH_SHORT).show()
                }
                Log.e(TAG, "Error WebSocket", t)
            }

            override fun onClosed(webSocket: WebSocket, code: Int, reason: String) {
                runOnUiThread {
                    tvStatus.text = "●"
                    tvStatus.setTextColor(Color.GRAY)
                    btnConnect.isEnabled = true
                }
                Log.d(TAG, "WebSocket cerrado")
            }
        })
    }

    private fun togglePixel(x: Int, y: Int) {
        // Invertir estado
        matrixState[y][x] = drawState

        // Actualizar UI
        runOnUiThread {
            buttons[y][x]?.setBackgroundColor(
                if (matrixState[y][x]) Color.YELLOW else Color.DKGRAY
            )
        }

        // Enviar al ESP32
        sendPixel(x, y, matrixState[y][x])
    }

    private fun sendPixel(x: Int, y: Int, state: Boolean) {
        val json = JSONObject().apply {
            put("cmd", "setPixel")
            put("x", x)
            put("y", y)
            put("state", if (state) 1 else 0)
            put("timestamp", System.currentTimeMillis())  // Para medir latencia
        }

        webSocket?.send(json.toString())
        Log.d(TAG, "Enviado: $json")
    }

    private fun clearMatrix() {
        // Limpiar estado local
        for (y in 0 until MATRIX_HEIGHT) {
            for (x in 0 until MATRIX_WIDTH) {
                matrixState[y][x] = false
                buttons[y][x]?.setBackgroundColor(Color.DKGRAY)
            }
        }

        // Enviar comando clear
        val json = JSONObject().apply {
            put("cmd", "clear")
        }
        webSocket?.send(json.toString())
        Log.d(TAG, "Matriz limpiada")
    }

    private fun sendAnimation(animType: String) {
        val json = JSONObject().apply {
            put("cmd", "animation")
            put("animType", animType)
        }
        webSocket?.send(json.toString())
        Log.d(TAG, "Animación enviada: $animType")
    }

    override fun onDestroy() {
        super.onDestroy()
        webSocket?.close(1000, "App cerrada")
    }
}