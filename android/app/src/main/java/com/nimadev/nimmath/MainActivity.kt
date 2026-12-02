package com.nimadev.nimmath

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.compose.animation.animateColorAsState
import androidx.compose.animation.core.animateFloatAsState
import androidx.compose.animation.core.tween
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.grid.GridCells
import androidx.compose.foundation.lazy.grid.LazyVerticalGrid
import androidx.compose.foundation.lazy.grid.items
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.scale
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlin.math.pow

// ---------------------------------------------------------------- palette
private val Bg = Color(0xFF1E1E2E)
private val Display = Color(0xFF181825)
private val DigCol = Color(0xFF313244)
private val OpCol = Color(0xFF45475A)
private val FuncCol = Color(0xFF585B70)
private val Accent = Color(0xFF89B4FA)
private val EqualCol = Color(0xFFA6E3A1)
private val DangerCol = Color(0xFFF38BA8)
private val Txt = Color(0xFFCDD6F4)
private val TxtDim = Color(0xFF7F849C)

enum class Mode(val label: String) { SIMPLE("Simple"), ADVANCED("Advanced"), FULL("Full") }

private data class Btn(
    val label: String,
    val insert: String = label,
    val kind: BtnKind = BtnKind.DIGIT,
    val action: BtnAction = BtnAction.INSERT,
)

private enum class BtnKind { DIGIT, OP, FUNC, EQUAL, DANGER }
private enum class BtnAction { INSERT, EQUALS, CLEAR, BACK }

// A group of every function in FULL mode.
private data class FullGroup(val title: String, val buttons: List<Btn>)

private val fullGroups: List<FullGroup> = listOf(
    FullGroup("Powers", listOf(
        Btn("√", "sqrt(", BtnKind.FUNC), Btn("cbrt", "cbrt(", BtnKind.FUNC),
        Btn("root", "root(", BtnKind.FUNC), Btn("abs", "abs(", BtnKind.FUNC),
        Btn("sign", "sign(", BtnKind.FUNC), Btn("square", "square(", BtnKind.FUNC),
        Btn("cube", "cube(", BtnKind.FUNC), Btn("pow", "pow(", BtnKind.FUNC),
        Btn("ipow", "ipow(", BtnKind.FUNC), Btn("exp", "exp(", BtnKind.FUNC),
        Btn("exp2", "exp2(", BtnKind.FUNC), Btn("exp10", "exp10(", BtnKind.FUNC),
        Btn("expm1", "expm1(", BtnKind.FUNC), Btn("hypot", "hypot(", BtnKind.FUNC),
        Btn("π", "pi", BtnKind.FUNC),
    )),
    FullGroup("Trig", listOf(
        Btn("sin", "sin(", BtnKind.FUNC), Btn("cos", "cos(", BtnKind.FUNC),
        Btn("tan", "tan(", BtnKind.FUNC), Btn("cot", "cot(", BtnKind.FUNC),
        Btn("sec", "sec(", BtnKind.FUNC), Btn("csc", "csc(", BtnKind.FUNC),
        Btn("asin", "asin(", BtnKind.FUNC), Btn("acos", "acos(", BtnKind.FUNC),
        Btn("atan", "atan(", BtnKind.FUNC), Btn("acot", "acot(", BtnKind.FUNC),
        Btn("asec", "asec(", BtnKind.FUNC), Btn("acsc", "acsc(", BtnKind.FUNC),
        Btn("atan2", "atan2(", BtnKind.FUNC), Btn("deg2rad", "deg2rad(", BtnKind.FUNC),
        Btn("rad2deg", "rad2deg(", BtnKind.FUNC),
    )),
    FullGroup("Hyperbolic", listOf(
        Btn("sinh", "sinh(", BtnKind.FUNC), Btn("cosh", "cosh(", BtnKind.FUNC),
        Btn("tanh", "tanh(", BtnKind.FUNC), Btn("coth", "coth(", BtnKind.FUNC),
        Btn("sech", "sech(", BtnKind.FUNC), Btn("csch", "csch(", BtnKind.FUNC),
        Btn("asinh", "asinh(", BtnKind.FUNC), Btn("acosh", "acosh(", BtnKind.FUNC),
        Btn("atanh", "atanh(", BtnKind.FUNC), Btn("acoth", "acoth(", BtnKind.FUNC),
        Btn("asech", "asech(", BtnKind.FUNC), Btn("acsch", "acsch(", BtnKind.FUNC),
    )),
    FullGroup("Logs", listOf(
        Btn("ln", "ln(", BtnKind.FUNC), Btn("log", "log(", BtnKind.FUNC),
        Btn("log2", "log2(", BtnKind.FUNC), Btn("logb", "logb(", BtnKind.FUNC),
        Btn("log1p", "log1p(", BtnKind.FUNC), Btn("floor", "floor(", BtnKind.FUNC),
        Btn("ceil", "ceil(", BtnKind.FUNC), Btn("round", "round(", BtnKind.FUNC),
        Btn("trunc", "trunc(", BtnKind.FUNC), Btn("frac", "frac(", BtnKind.FUNC),
        Btn("min", "min(", BtnKind.FUNC), Btn("max", "max(", BtnKind.FUNC),
        Btn("clamp", "clamp(", BtnKind.FUNC), Btn("e", "e", BtnKind.FUNC),
        Btn("τ", "tau", BtnKind.FUNC),
    )),
    FullGroup("Special", listOf(
        Btn("gamma", "gamma(", BtnKind.FUNC), Btn("lgamma", "lgamma(", BtnKind.FUNC),
        Btn("erf", "erf(", BtnKind.FUNC), Btn("erfc", "erfc(", BtnKind.FUNC),
        Btn("erfinv", "erfinv(", BtnKind.FUNC), Btn("sinc", "sinc(", BtnKind.FUNC),
        Btn("beta", "beta(", BtnKind.FUNC), Btn("lbeta", "lbeta(", BtnKind.FUNC),
        Btn("igamma", "igamma(", BtnKind.FUNC), Btn("igammac", "igammac(", BtnKind.FUNC),
        Btn("ibeta", "ibeta(", BtnKind.FUNC), Btn("Legndr", "legendre(", BtnKind.FUNC),
        Btn("sbesslJ", "sbesselj(", BtnKind.FUNC), Btn("sbesslY", "sbessely(", BtnKind.FUNC),
        Btn("besselj", "besselj(", BtnKind.FUNC),
    )),
    FullGroup("Counting", listOf(
        Btn("fact", "fact(", BtnKind.FUNC), Btn("fact2", "fact2(", BtnKind.FUNC),
        Btn("perm", "perm(", BtnKind.FUNC), Btn("comb", "comb(", BtnKind.FUNC),
        Btn("gcd", "gcd(", BtnKind.FUNC), Btn("lcm", "lcm(", BtnKind.FUNC),
        Btn("fib", "fib(", BtnKind.FUNC), Btn("prime", "prime(", BtnKind.FUNC),
        Btn("nextprime", "nextprime(", BtnKind.FUNC), Btn("prevprime", "prevprime(", BtnKind.FUNC),
        Btn("totient", "totient(", BtnKind.FUNC), Btn("modpow", "modpow(", BtnKind.FUNC),
        Btn("isdiv", "isdivisible(", BtnKind.FUNC), Btn("#facts", "nfactors(", BtnKind.FUNC),
        Btn("nthroot", "nthroot(", BtnKind.FUNC),
    )),
    FullGroup("Complex", listOf(
        Btn("|a+bi|", "cabs(", BtnKind.FUNC), Btn("arg", "carg(", BtnKind.FUNC),
    )),
    FullGroup("Stats", listOf(
        Btn("mean", "mean(", BtnKind.FUNC), Btn("median", "median(", BtnKind.FUNC),
        Btn("mode", "mode(", BtnKind.FUNC), Btn("variance", "variance(", BtnKind.FUNC),
        Btn("stddev", "stddev(", BtnKind.FUNC), Btn("pvariance", "pvariance(", BtnKind.FUNC),
        Btn("svariance", "svariance(", BtnKind.FUNC), Btn("sum", "sum(", BtnKind.FUNC),
        Btn("product", "product(", BtnKind.FUNC), Btn("min>", "amin(", BtnKind.FUNC),
        Btn("max>", "amax(", BtnKind.FUNC), Btn("sumsq", "sumsq(", BtnKind.FUNC),
        Btn("mad", "mad(", BtnKind.FUNC), Btn("dot", "dot(", BtnKind.FUNC),
    )),
    FullGroup("Distrib", listOf(
        Btn("ncdf", "ncdf(", BtnKind.FUNC), Btn("npdf", "npdf(", BtnKind.FUNC),
        Btn("ninv", "ninv(", BtnKind.FUNC), Btn("chicdf", "chicdf(", BtnKind.FUNC),
        Btn("chiinv", "chiinv(", BtnKind.FUNC), Btn("tcdf", "tcdf(", BtnKind.FUNC),
        Btn("tinv", "tinv(", BtnKind.FUNC), Btn("fcdf", "fcdf(", BtnKind.FUNC),
        Btn("finv", "finv(", BtnKind.FUNC),
    )),
    FullGroup("Constants", listOf(
        Btn("π", "pi", BtnKind.FUNC), Btn("e", "e", BtnKind.FUNC),
        Btn("φ", "phi", BtnKind.FUNC), Btn("τ", "tau", BtnKind.FUNC),
        Btn("√2", "sqrt2", BtnKind.FUNC), Btn("√3", "sqrt3", BtnKind.FUNC),
        Btn("ln2", "ln2", BtnKind.FUNC), Btn("ln10", "ln10", BtnKind.FUNC),
        Btn("log2e", "log2e", BtnKind.FUNC), Btn("log10e", "log10e", BtnKind.FUNC),
        Btn("γ", "eulergamma", BtnKind.FUNC), Btn("catalan", "catalan", BtnKind.FUNC),
        Btn("apéry", "apery", BtnKind.FUNC), Btn("lnπ", "lnpi", BtnKind.FUNC),
        Btn("√½", "sqrthalf", BtnKind.FUNC),
    )),
)

private val advancedButtons = listOf(
    Btn("sin", "sin(", BtnKind.FUNC), Btn("cos", "cos(", BtnKind.FUNC),
    Btn("tan", "tan(", BtnKind.FUNC), Btn("ln", "ln(", BtnKind.FUNC),
    Btn("√", "sqrt(", BtnKind.FUNC), Btn("(", "(", BtnKind.FUNC),
    Btn(")", ")", BtnKind.FUNC), Btn("^", "^", BtnKind.FUNC),
    Btn("π", "pi", BtnKind.FUNC), Btn("e", "e", BtnKind.FUNC),
)

private fun digitPad(fullMode: Boolean): List<Btn> = listOf(
    Btn("7", kind = BtnKind.DIGIT), Btn("8", kind = BtnKind.DIGIT),
    Btn("9", kind = BtnKind.DIGIT), Btn("÷", "/", BtnKind.OP),
    Btn("C", kind = BtnKind.DANGER, action = BtnAction.CLEAR),
    Btn("4", kind = BtnKind.DIGIT), Btn("5", kind = BtnKind.DIGIT),
    Btn("6", kind = BtnKind.DIGIT), Btn("×", "*", BtnKind.OP),
    Btn("⌫", kind = BtnKind.OP, action = BtnAction.BACK),
    Btn("1", kind = BtnKind.DIGIT), Btn("2", kind = BtnKind.DIGIT),
    Btn("3", kind = BtnKind.DIGIT), Btn("−", "-", BtnKind.OP),
    if (fullMode) Btn(",", kind = BtnKind.OP) else Btn("%", "%", BtnKind.OP),
    Btn("0", kind = BtnKind.DIGIT), Btn(".", kind = BtnKind.DIGIT),
    Btn("±", "-", BtnKind.OP), Btn("+", "+", BtnKind.OP),
    Btn("=", kind = BtnKind.EQUAL, action = BtnAction.EQUALS),
)

class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()
        setContent {
            MaterialTheme(colorScheme = darkColorScheme(
                background = Bg, surface = Display, primary = Accent)) {
                Surface(color = Bg, modifier = Modifier.fillMaxSize()) {
                    CalculatorScreen()
                }
            }
        }
    }
}

private fun fmt(v: Double): String {
    if (v.isNaN()) return "undefined"
    if (v.isInfinite()) return if (v > 0) "∞" else "-∞"
    val s = "%.12g".format(v)
    return s
}

private fun balance(s: String): Int {
    var d = 0
    for (c in s) { if (c == '(') d++; else if (c == ')') d = if (d > 0) d - 1 else 0 }
    return d
}

@Composable
private fun CalculatorScreen() {
    var expr by remember { mutableStateOf("") }
    var result by remember { mutableStateOf("") }
    var hasResult by remember { mutableStateOf(false) }
    var mode by remember { mutableStateOf(Mode.SIMPLE) }
    var groupIndex by remember { mutableIntStateOf(0) }
    var angle by remember { mutableIntStateOf(NativeEngine.angleMode().id) }

    fun insert(text: String) {
        if (hasResult) {
            val startsFresh = text.isNotEmpty() &&
                (text[0].isDigit() || text[0] == '.' || text[0] == '(')
            if (startsFresh) expr = result
            hasResult = false
        }
        expr += text
    }

    fun evaluate() {
        if (expr.isBlank()) return
        var closed = expr
        repeat(balance(expr)) { closed += ')' }
        val r = NativeEngine.evaluate(closed)
        expr = closed
        result = if (r.ok) fmt(r.value) else "Error: ${r.error}"
        hasResult = true
    }

    fun backspace() {
        if (expr.isEmpty()) return
        if (expr.length >= 4 && expr.last() == '(') {
            val head = expr.dropLast(1)
            val cut = head.trimEnd { it.isLetter() }
            expr = if (cut.length < head.length) cut else expr.dropLast(1)
        } else {
            expr = expr.dropLast(1)
        }
    }

    fun handle(b: Btn) {
        when (b.action) {
            BtnAction.INSERT -> insert(b.insert)
            BtnAction.EQUALS -> evaluate()
            BtnAction.CLEAR -> { expr = ""; result = ""; hasResult = false }
            BtnAction.BACK -> backspace()
        }
    }

    Column(
        modifier = Modifier.fillMaxSize().statusBarsPadding().imePadding().padding(14.dp),
        verticalArrangement = Arrangement.spacedBy(8.dp),
    ) {
        DisplayPanel(expr, result, hasResult, mode, angle)

        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            SmallButton("Mode: ${mode.label} ▶", Modifier.weight(1f)) {
                mode = Mode.entries[(mode.ordinal + 1) % Mode.entries.size]
                groupIndex = 0
            }
            SmallButton(
                "Angle: ${if (angle == 1) "DEG" else if (angle == 2) "GRAD" else "RAD"}",
                Modifier.weight(1f),
            ) {
                angle = (angle + 1) % 3
                NativeEngine.setAngleMode(NativeEngine.AngleMode.entries[angle])
            }
        }

        when (mode) {
            Mode.SIMPLE -> Unit
            Mode.ADVANCED -> ButtonGrid(advancedButtons, ::handle, columns = 5)
            Mode.FULL -> {
                val g = fullGroups[groupIndex]
                Row(
                    horizontalArrangement = Arrangement.spacedBy(8.dp),
                    verticalAlignment = Alignment.CenterVertically,
                ) {
                    SmallButton("◀", Modifier.width(56.dp)) {
                        groupIndex = (groupIndex + fullGroups.size - 1) % fullGroups.size
                    }
                    Text(
                        g.title,
                        color = Txt,
                        fontWeight = FontWeight.SemiBold,
                        textAlign = TextAlign.Center,
                        modifier = Modifier.weight(1f),
                    )
                    SmallButton("▶", Modifier.width(56.dp)) {
                        groupIndex = (groupIndex + 1) % fullGroups.size
                    }
                }
                ButtonGrid(g.buttons, ::handle, columns = 5, fixedRows = 3)
            }
        }

        Spacer(Modifier.weight(1f))
        ButtonGrid(digitPad(mode == Mode.FULL), ::handle, columns = 5)
    }
}

@Composable
private fun DisplayPanel(expr: String, result: String, hasResult: Boolean, mode: Mode, angle: Int) {
    Column(
        modifier = Modifier
            .fillMaxWidth()
            .background(Display, RoundedCornerShape(16.dp))
            .padding(16.dp),
        horizontalAlignment = Alignment.End,
        verticalArrangement = Arrangement.spacedBy(6.dp),
    ) {
        Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceBetween) {
            Text("${mode.label.uppercase()} · " +
                (if (angle == 1) "DEG" else if (angle == 2) "GRAD" else "RAD"),
                color = TxtDim, fontSize = 12.sp)
        }
        Text(
            expr.ifEmpty { "0" },
            color = Txt,
            fontSize = 30.sp,
            fontWeight = FontWeight.Medium,
            maxLines = 1,
            overflow = TextOverflow.Ellipsis,
            textAlign = TextAlign.End,
            modifier = Modifier.fillMaxWidth(),
        )
        if (result.isNotEmpty()) {
            val scale by animateFloatAsState(if (hasResult) 1f else 0.9f,
                animationSpec = tween(220), label = "res")
            Text(
                result,
                color = if (result.startsWith("Error")) DangerCol else EqualCol,
                fontSize = 24.sp,
                maxLines = 1,
                overflow = TextOverflow.Ellipsis,
                textAlign = TextAlign.End,
                modifier = Modifier.fillMaxWidth().scale(scale),
            )
        }
    }
}

@Composable
private fun ButtonGrid(buttons: List<Btn>, onClick: (Btn) -> Unit, columns: Int, fixedRows: Int = 0) {
    if (fixedRows > 0) {
        // Fixed number of rows for the full-mode group list; fill gaps with blanks.
        val rows = (buttons.size + columns - 1) / columns
        Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
            for (r in 0 until fixedRows) {
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    for (c in 0 until columns) {
                        val i = r * columns + c
                        Box(Modifier.weight(1f)) {
                            if (i < buttons.size && r < rows) {
                                CalcKey(buttons[i], onClick, Modifier.fillMaxWidth())
                            }
                        }
                    }
                }
            }
        }
    } else {
        Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
            buttons.chunked(columns).forEach { row ->
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    row.forEach { b -> Box(Modifier.weight(1f)) { CalcKey(b, onClick, Modifier.fillMaxWidth()) } }
                    repeat(columns - row.size) { Spacer(Modifier.weight(1f)) }
                }
            }
        }
    }
}

@Composable
private fun CalcKey(b: Btn, onClick: (Btn) -> Unit, modifier: Modifier = Modifier) {
    val base = when (b.kind) {
        BtnKind.EQUAL -> EqualCol
        BtnKind.DANGER -> DangerCol
        BtnKind.FUNC -> FuncCol
        BtnKind.OP -> OpCol
        BtnKind.DIGIT -> DigCol
    }
    val pressed = remember { mutableStateOf(false) }
    val scale by animateFloatAsState(if (pressed.value) 0.93f else 1f, tween(90), label = "press")
    val bg by animateColorAsState(base, tween(120), label = "bg")
    val textColor = when (b.kind) {
        BtnKind.EQUAL -> Color(0xFF181825)
        BtnKind.DANGER -> Color(0xFF28141C)
        else -> Txt
    }
    Surface(
        color = bg,
        shape = RoundedCornerShape(12.dp),
        modifier = modifier.height(52.dp).scale(scale),
        onClick = { pressed.value = true; onClick(b); pressed.value = false },
    ) {
        Box(contentAlignment = Alignment.Center) {
            Text(b.label, color = textColor, fontSize = if (b.label.length > 5) 13.sp else 18.sp,
                maxLines = 1, overflow = TextOverflow.Ellipsis)
        }
    }
}

@Composable
private fun SmallButton(label: String, modifier: Modifier = Modifier, onClick: () -> Unit) {
    Surface(color = FuncCol, shape = RoundedCornerShape(10.dp),
        modifier = modifier.height(44.dp), onClick = onClick) {
        Box(contentAlignment = Alignment.Center) {
            Text(label, color = Txt, fontSize = 14.sp, maxLines = 1)
        }
    }
}