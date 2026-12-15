// GS frame dump (zip archive of GS RAM, register state XML and packets) -> CFrameDump::Read, as the
// frame debugger loads a dump, then IdentifyDrawingKicks over the decoded register writes.
#include <cstdint>
#include <stdexcept>
#include "PtrStream.h"
#include "FrameDump.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	// A ZIP archive ends with an end-of-central-directory record of at least 22 bytes (PKWARE
	// APPNOTE 4.3.16); anything shorter is not a ZIP archive. (Framework::CZipArchiveReader seeks
	// to end-4 before checking, which spins forever on a stream shorter than 4 bytes.)
	if(size < 22) return -1;
	Framework::CPtrStream stream(data, size);
	try
	{
		CFrameDump dump;
		dump.Read(stream);
		dump.IdentifyDrawingKicks();
	}
	catch(const std::exception&)
	{
	}
	return 0;
}
