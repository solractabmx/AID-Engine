package hu.aidgames.aidengine.testbed

import org.json.JSONArray
import org.json.JSONObject
import java.io.File
import java.util.PriorityQueue
import kotlin.math.abs
import kotlin.math.floor
import kotlin.math.hypot

/** Sparse runtime tile storage. Only chunks intersecting the camera/player window are returned. */
class RuntimeChunkTilemap(val chunkSize: Int = 32) {
    data class Cell(val x: Int, val z: Int, val tile: Int)
    data class ChunkKey(val x: Int, val z: Int)
    private val cells = LinkedHashMap<ChunkKey, MutableMap<Long, Cell>>()
    private fun key(x: Int, z: Int) = ChunkKey(Math.floorDiv(x, chunkSize), Math.floorDiv(z, chunkSize))
    private fun cellKey(x: Int, z: Int) = (x.toLong() shl 32) xor (z.toLong() and 0xffffffffL)
    fun set(x: Int, z: Int, tile: Int) { require(tile in 0..65535); cells.getOrPut(key(x,z)){ linkedMapOf() }[cellKey(x,z)] = Cell(x,z,tile) }
    fun get(x: Int, z: Int): Int? = cells[key(x,z)]?.get(cellKey(x,z))?.tile
    fun remove(x: Int, z: Int) { val k=key(x,z); cells[k]?.remove(cellKey(x,z)); if(cells[k]?.isEmpty()==true) cells.remove(k) }
    fun visible(minX: Int, minZ: Int, maxX: Int, maxZ: Int): List<Cell> {
        val out=ArrayList<Cell>()
        val minCx=Math.floorDiv(minX,chunkSize); val maxCx=Math.floorDiv(maxX,chunkSize)
        val minCz=Math.floorDiv(minZ,chunkSize); val maxCz=Math.floorDiv(maxZ,chunkSize)
        for(cz in minCz..maxCz) for(cx in minCx..maxCx) cells[ChunkKey(cx,cz)]?.values?.forEach { if(it.x in minX..maxX && it.z in minZ..maxZ) out.add(it) }
        return out
    }
    fun chunkCount()=cells.size
    fun cellCount()=cells.values.sumOf { it.size }
    fun toJson(): JSONObject { val a=JSONArray(); cells.entries.sortedWith(compareBy({it.key.z},{it.key.x})).forEach { (_,m)->m.values.forEach { a.put(JSONObject().put("x",it.x).put("z",it.z).put("tile",it.tile)) } }; return JSONObject().put("chunkSize",chunkSize).put("cells",a) }
    companion object { fun fromJson(j: JSONObject?): RuntimeChunkTilemap { val size=(j?.optInt("chunkSize",32)?:32).coerceIn(8,128); val m=RuntimeChunkTilemap(size); val a=j?.optJSONArray("cells")?:return m; for(i in 0 until a.length()){val c=a.optJSONObject(i)?:continue;m.set(c.optInt("x"),c.optInt("z"),c.optInt("tile"))};return m } }
}

data class NavPolygon(val id: String, val vertices: List<Pair<Float,Float>>, val neighbors: Set<String> = emptySet()) {
    init { require(vertices.size in 3..64); require(abs(area(vertices)) > .0001f) }
    val center: Pair<Float,Float> get() = vertices.map{it.first}.average().toFloat() to vertices.map{it.second}.average().toFloat()
    companion object { private fun area(p:List<Pair<Float,Float>>):Float { var a=0f;for(i in p.indices){val x=p[i];val y=p[(i+1)%p.size];a+=x.first*y.second-y.first*x.second};return a*.5f } }
}

/** A* over authored navigation polygons. Neighbor links are explicit and stable across saves. */
class NavigationPathfinder(polygons: List<NavPolygon>) {
    private val nodes=polygons.associateBy{it.id}
    fun findPath(startId:String, goalId:String):List<Pair<Float,Float>> {
        if(startId !in nodes || goalId !in nodes) return emptyList()
        data class Entry(val id:String,val score:Float)
        val open=PriorityQueue<Entry>(compareBy{it.score}); val g=HashMap<String,Float>(); val came=HashMap<String,String>()
        g[startId]=0f;open.add(Entry(startId,0f))
        while(open.isNotEmpty()) { val current=open.poll().id;if(current==goalId)break
            val a=nodes[current]?:continue
            for(next in a.neighbors){val b=nodes[next]?:continue;val ac=a.center;val bc=b.center;val cost=hypot(ac.first-bc.first,ac.second-bc.second);val candidate=(g[current]?:Float.POSITIVE_INFINITY)+cost
                if(candidate<(g[next]?:Float.POSITIVE_INFINITY)){came[next]=current;g[next]=candidate;val target=nodes[goalId]!!.center;open.add(Entry(next,candidate+hypot(bc.first-target.first,bc.second-target.second)))}}
        }
        if(startId!=goalId && goalId !in came)return emptyList()
        val ids=mutableListOf(goalId);var cursor=goalId;while(cursor!=startId){cursor=came[cursor]?:return emptyList();ids.add(cursor)};ids.reverse();return ids.mapNotNull{nodes[it]?.center}
    }
}

data class RuntimeTrigger(val id:String,val action:String,val target:String,val once:Boolean=true)
class TriggerEventRuntime(triggers:List<RuntimeTrigger>) {
    private val byId=triggers.associateBy{it.id}; private val fired=HashSet<String>()
    fun enter(triggerId:String):RuntimeTrigger? { val t=byId[triggerId]?:return null;if(t.once && !fired.add(triggerId))return null;return t }
    fun reset(){fired.clear()}
}

/** Resolves nested prefab dependencies before placement; rejects cycles, traversal and missing files. */
class PrefabDependencyResolver(private val root:File) {
    data class Result(val orderedFiles:List<File>,val missing:List<String>,val cycle:List<String>) { val valid get()=missing.isEmpty()&&cycle.isEmpty() }
    fun resolve(entry:File):Result {
        val ordered=linkedSetOf<File>();val missing=linkedSetOf<String>();val visiting=linkedSetOf<String>();val visited=HashSet<String>();val cycle=linkedSetOf<String>()
        fun visit(file:File) {
            val canonical=runCatching{file.canonicalFile}.getOrNull() ?: run { missing.add(file.path);return }
            if(!canonical.toPath().startsWith(root.canonicalFile.toPath())){missing.add(file.path);return}
            val key=canonical.path;if(key in visiting){cycle.add(key);return};if(!visited.add(key))return
            if(!canonical.isFile){missing.add(key);return}
            visiting.add(key)
            runCatching { JSONObject(canonical.readText()).optJSONArray("prefabDependencies") }.getOrNull()?.let { deps ->
                for(i in 0 until deps.length()){val raw=deps.optString(i);if(raw.isBlank()||raw.contains("..")){missing.add(raw);continue};visit(File(root,raw))}
            }
            visiting.remove(key);ordered.add(canonical)
        }
        visit(entry);return Result(ordered.toList(),missing.toList(),cycle.toList())
    }
}
