// Memory-card save archive (PSU / XPS / MAX / memory-card dump) -> CSaveImporter::ImportSave, the
// "Import save" path of the memory card manager. Files are extracted into a fresh scratch directory
// under $TMPDIR (two levels deep, so a one-level "../" name still lands inside it); the whole
// scratch directory is removed after each input, so no state carries over. (The MAX importer's LZARI
// decoder used to read uninitialized stack left by earlier inputs; mayhem/CMakeLists.txt zero-inits
// that file's locals, so each input's result depends on that input only.)
#include <cstdint>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <system_error>
#include "PtrStream.h"
#include "filesystem_def.h"
#include "saves/SaveImporter.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	const char* tmp = getenv("TMPDIR");
	std::string tmpl = std::string(tmp && *tmp ? tmp : "/tmp") + "/play_save_XXXXXX";
	if(!mkdtemp(tmpl.data())) return 0;
	fs::path root(tmpl);
	fs::path out = root / "a" / "b";
	std::error_code ec;
	fs::create_directories(out, ec);
	Framework::CPtrStream stream(data, size);
	try
	{
		CSaveImporter::ImportSave(stream, out, [](const fs::path&) { return CSaveImporterBase::OVERWRITE_YESTOALL; });
	}
	catch(const std::exception&)
	{
	}
	fs::remove_all(root, ec);
	return 0;
}
