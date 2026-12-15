// PS2 save icon (.ico in a save directory) -> CIcon (header, shapes, animation, RLE texture).
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <vector>
#include "PtrStream.h"
#include "saves/Icon.h"

#ifdef PLAY_FUZZ_LIBFUZZER
// CIcon sizes new[] straight from the file's shape and vertex counts (Icon.cpp:119/122), so most
// mutated headers ask for hundreds of MB to GB. Above libFuzzer's default 2 GB malloc limit that is
// reported at once, but just below it each input crawls (or the run's triage replay is interrupted
// with no frame). A PS2 icon lives on an 8 MB memory card, so 256 MB is far above any real file: an
// allocation past it is reported immediately, with its Icon.cpp frame, as the same CWE-789 finding.
// Only added when the caller didn't pass -malloc_limit_mb itself; libFuzzer builds only (the
// -standalone reproducer takes file names, not flags).
// What this limit can't catch, and why the target stays slow (~17 execs/s on Mayhem): ReadVertices
// makes one new[] per shape, so a header with e.g. 0x100001 shapes x 109 vertices asks for ~1.4 GB in
// a million allocations each far below any per-allocation limit, before the first vertex is read.
// When the read then runs off the end, the constructor throws and ~CIcon never runs, so all of it
// leaks. Play! puts no bound on either count (nothing in the tree constructs CIcon but this harness),
// so there is no upstream limit to apply here. Rejecting such headers would hide the finding.
extern "C" int LLVMFuzzerInitialize(int* argc, char*** argv)
{
	static char limit[] = "-malloc_limit_mb=256";
	static std::vector<char*> args;
	for(int i = 0; i < *argc; i++)
	{
		if(strncmp((*argv)[i], "-malloc_limit_mb=", 17) == 0) return 0;
	}
	args.assign(*argv, *argv + *argc);
	args.insert(args.begin() + 1, limit);
	args.push_back(nullptr);
	*argc = static_cast<int>(args.size() - 1);
	*argv = args.data();
	return 0;
}
#endif

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	Framework::CPtrStream stream(data, size);
	try
	{
		CIcon icon(stream);
		volatile float acc = 0;
		for(unsigned int s = 0; s < icon.GetShapeCount(); s++)
		{
			auto shape = icon.GetShape(s);
			if(shape && icon.GetVertexCount()) acc = acc + shape[0].nX + shape[icon.GetVertexCount() - 1].nZ;
		}
		auto tc = icon.GetTexCoords();
		if(tc && icon.GetVertexCount()) acc = acc + tc[icon.GetVertexCount() - 1].nT;
		for(unsigned int f = 0; f < icon.GetFrameCount(); f++)
		{
			auto frame = icon.GetFrame(f);
			if(frame && frame->nKeyCount) acc = acc + frame->pKeys[frame->nKeyCount - 1].nAmplitude;
		}
		auto tex = icon.GetTexture();
		if(tex) acc = acc + tex[0] + tex[128 * 128 - 1];
	}
	catch(const std::exception&)
	{
	}
	return 0;
}
