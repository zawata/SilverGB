package com.zawata.silvergb

import android.app.Activity
import android.content.Context
import android.content.Intent
import android.net.Uri
import android.provider.DocumentsContract
import android.provider.OpenableColumns
import com.facebook.react.bridge.ActivityEventListener
import com.facebook.react.bridge.Arguments
import com.facebook.react.bridge.Promise
import com.facebook.react.bridge.ReactApplicationContext
import com.facebook.react.bridge.WritableArray
import com.facebook.react.bridge.WritableMap
import com.facebook.react.module.annotations.ReactModule
import com.zawata.silvergb.specs.NativeRomLibrarySpec

@ReactModule(name = RomLibraryModule.NAME)
class RomLibraryModule(private val reactContext: ReactApplicationContext) :
    NativeRomLibrarySpec(reactContext), ActivityEventListener {

    init {
        reactContext.addActivityEventListener(this)
    }

    private var pendingTreePromise: Promise? = null
    private var pendingFilePromise: Promise? = null

    private val prefs by lazy {
        reactContext.getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE)
    }

    // --- Folder tree --------------------------------------------------------

    override fun chooseRomFolder(promise: Promise) {
        val activity = currentActivity
        if (activity == null) {
            promise.reject("NO_ACTIVITY", "No current activity")
            return
        }
        pendingTreePromise = promise
        val intent = Intent(Intent.ACTION_OPEN_DOCUMENT_TREE).apply {
            addFlags(
                Intent.FLAG_GRANT_READ_URI_PERMISSION or
                    Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION
            )
        }
        try {
            activity.startActivityForResult(intent, REQ_CHOOSE_TREE)
        } catch (t: Throwable) {
            pendingTreePromise = null
            promise.reject("LAUNCH_FAILED", t)
        }
    }

    override fun getRomFolderName(promise: Promise) {
        val uri = persistedTreeUri()
        promise.resolve(if (uri == null) "" else displayNameForTree(uri))
    }

    override fun clearRomFolder(promise: Promise) {
        persistedTreeUri()?.let { uri ->
            try {
                reactContext.contentResolver.releasePersistableUriPermission(
                    uri, Intent.FLAG_GRANT_READ_URI_PERMISSION
                )
            } catch (_: Throwable) { /* permission may already be gone */ }
        }
        prefs.edit().remove(KEY_TREE_URI).apply()
        promise.resolve(null)
    }

    override fun listRoms(promise: Promise) {
        val out = Arguments.createMap()
        val treeUri = persistedTreeUri()
        if (treeUri == null) {
            out.putArray("entries", Arguments.createArray())
            promise.resolve(out)
            return
        }
        try {
            out.putArray("entries", enumerateRoms(treeUri))
            promise.resolve(out)
        } catch (t: Throwable) {
            promise.reject("LIST_FAILED", t)
        }
    }

    // --- One-off file picker ------------------------------------------------

    override fun pickRomFileOneOff(promise: Promise) {
        val activity = currentActivity
        if (activity == null) {
            promise.reject("NO_ACTIVITY", "No current activity")
            return
        }
        pendingFilePromise = promise
        val intent = Intent(Intent.ACTION_OPEN_DOCUMENT).apply {
            addCategory(Intent.CATEGORY_OPENABLE)
            type = "*/*"
            addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)
        }
        try {
            activity.startActivityForResult(intent, REQ_PICK_FILE)
        } catch (t: Throwable) {
            pendingFilePromise = null
            promise.reject("LAUNCH_FAILED", t)
        }
    }

    // --- Loading ------------------------------------------------------------

    override fun loadRomByUri(uri: String, mode: Double, promise: Promise) {
        try {
            val parsed = Uri.parse(uri)
            val bytes = reactContext.contentResolver
                .openInputStream(parsed)
                ?.use { it.readBytes() }
                ?: return promise.reject("READ_FAILED", "Could not open URI")
            val ok = nativeLoadRom(bytes, mode.toInt())
            promise.resolve(ok)
        } catch (t: Throwable) {
            promise.reject("LOAD_FAILED", t)
        }
    }

    override fun addListener(eventName: String) {}
    override fun removeListeners(count: Double) {}

    // --- Activity result ----------------------------------------------------

    override fun onActivityResult(
        activity: Activity?,
        requestCode: Int,
        resultCode: Int,
        data: Intent?,
    ) {
        when (requestCode) {
            REQ_CHOOSE_TREE -> handleTreeResult(resultCode, data)
            REQ_PICK_FILE -> handleFileResult(resultCode, data)
        }
    }

    override fun onNewIntent(intent: Intent?) {}

    private fun handleTreeResult(resultCode: Int, data: Intent?) {
        val promise = pendingTreePromise ?: return
        pendingTreePromise = null
        val uri = data?.data
        if (resultCode != Activity.RESULT_OK || uri == null) {
            val out = Arguments.createMap()
            out.putBoolean("cancelled", true)
            promise.resolve(out)
            return
        }
        try {
            reactContext.contentResolver.takePersistableUriPermission(
                uri, Intent.FLAG_GRANT_READ_URI_PERMISSION
            )
            prefs.edit().putString(KEY_TREE_URI, uri.toString()).apply()
            val out = Arguments.createMap()
            out.putString("uri", uri.toString())
            out.putString("displayName", displayNameForTree(uri))
            promise.resolve(out)
        } catch (t: Throwable) {
            promise.reject("PERSIST_FAILED", t)
        }
    }

    private fun handleFileResult(resultCode: Int, data: Intent?) {
        val promise = pendingFilePromise ?: return
        pendingFilePromise = null
        val uri = data?.data
        if (resultCode != Activity.RESULT_OK || uri == null) {
            val out = Arguments.createMap()
            out.putBoolean("cancelled", true)
            promise.resolve(out)
            return
        }
        try {
            promise.resolve(describeOpenableUri(uri))
        } catch (t: Throwable) {
            promise.reject("DESCRIBE_FAILED", t)
        }
    }

    // --- Helpers ------------------------------------------------------------

    private fun persistedTreeUri(): Uri? {
        val s = prefs.getString(KEY_TREE_URI, null) ?: return null
        return runCatching { Uri.parse(s) }.getOrNull()
    }

    private fun displayNameForTree(treeUri: Uri): String {
        val docId = runCatching { DocumentsContract.getTreeDocumentId(treeUri) }.getOrNull()
        // Tree doc IDs look like "primary:Documents/Roms" — the part after ':' is the path.
        return docId?.substringAfter(':', docId) ?: treeUri.lastPathSegment.orEmpty()
    }

    private fun describeOpenableUri(uri: Uri): WritableMap {
        val out = Arguments.createMap()
        out.putString("uri", uri.toString())
        var name: String? = null
        var size = 0L
        reactContext.contentResolver.query(
            uri,
            arrayOf(OpenableColumns.DISPLAY_NAME, OpenableColumns.SIZE),
            null, null, null,
        )?.use { c ->
            if (c.moveToFirst()) {
                val nameIdx = c.getColumnIndex(OpenableColumns.DISPLAY_NAME)
                val sizeIdx = c.getColumnIndex(OpenableColumns.SIZE)
                if (nameIdx >= 0) name = c.getString(nameIdx)
                if (sizeIdx >= 0 && !c.isNull(sizeIdx)) size = c.getLong(sizeIdx)
            }
        }
        out.putString("name", name ?: "unknown")
        out.putDouble("sizeBytes", size.toDouble())
        out.putString("kind", classifyKind(name))
        return out
    }

    private fun classifyKind(name: String?): String =
        when (name?.substringAfterLast('.', "")?.lowercase()) {
            "gb" -> "gb"
            "gbc" -> "gbc"
            "gba" -> "gba"
            else -> "unknown"
        }

    private fun enumerateRoms(treeUri: Uri): WritableArray {
        val docId = DocumentsContract.getTreeDocumentId(treeUri)
        val childrenUri = DocumentsContract.buildChildDocumentsUriUsingTree(treeUri, docId)
        val arr = Arguments.createArray()
        reactContext.contentResolver.query(
            childrenUri,
            arrayOf(
                DocumentsContract.Document.COLUMN_DOCUMENT_ID,
                DocumentsContract.Document.COLUMN_DISPLAY_NAME,
                DocumentsContract.Document.COLUMN_MIME_TYPE,
                DocumentsContract.Document.COLUMN_SIZE,
            ),
            null, null, null,
        )?.use { c ->
            val idIdx = c.getColumnIndex(DocumentsContract.Document.COLUMN_DOCUMENT_ID)
            val nameIdx = c.getColumnIndex(DocumentsContract.Document.COLUMN_DISPLAY_NAME)
            val mimeIdx = c.getColumnIndex(DocumentsContract.Document.COLUMN_MIME_TYPE)
            val sizeIdx = c.getColumnIndex(DocumentsContract.Document.COLUMN_SIZE)
            while (c.moveToNext()) {
                val mime = if (mimeIdx >= 0) c.getString(mimeIdx) else null
                if (mime == DocumentsContract.Document.MIME_TYPE_DIR) continue
                val name = if (nameIdx >= 0) c.getString(nameIdx) else null
                val kind = classifyKind(name)
                if (kind == "unknown") continue
                val childDocId = if (idIdx >= 0) c.getString(idIdx) else continue
                val childUri = DocumentsContract.buildDocumentUriUsingTree(treeUri, childDocId)
                val size = if (sizeIdx >= 0 && !c.isNull(sizeIdx)) c.getLong(sizeIdx) else 0L
                val entry = Arguments.createMap()
                entry.putString("uri", childUri.toString())
                entry.putString("name", name ?: "unknown")
                entry.putDouble("sizeBytes", size.toDouble())
                entry.putString("kind", kind)
                arr.pushMap(entry)
            }
        }
        return arr
    }

    companion object {
        const val NAME = "RomLibraryModule"

        private const val PREFS_NAME = "silvergb_rom_lib"
        private const val KEY_TREE_URI = "rom_folder_tree_uri"

        // Activity result request codes (chosen to not collide with anything in RN).
        private const val REQ_CHOOSE_TREE = 0x5C00
        private const val REQ_PICK_FILE = 0x5C01

        @JvmStatic external fun nativeLoadRom(bytes: ByteArray, mode: Int): Boolean
    }
}
