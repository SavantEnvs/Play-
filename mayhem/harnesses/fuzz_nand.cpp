// Namco System 147 NAND dump -> Namco::CSys147NANDReader, walked like tools/NamcoSys147NANDTools
// does (ExtractDir), without writing the extracted files. The root sector comes from the first
// byte of the input (the CLI takes it as an argument).
// Bounds kept by the harness (the CLI has none): directory recursion depth <= 8 and a total of
// 256 entries, files read only when <= 1 MiB, so one input cannot recurse forever or reserve 4 GiB.
#include <cstdint>
#include <stdexcept>
#include "PtrStream.h"
#include "iop/namco_sys147/NamcoSys147NANDReader.h"

static unsigned int g_entries;

static void Walk(Namco::CSys147NANDReader& reader, uint32 dirSector, unsigned int depth)
{
	if(depth > 8) return;
	auto dir = reader.ReadDirectory(dirSector);
	for(const auto& entry : dir)
	{
		if(++g_entries > 256) return;
		uint32 absSector = dirSector + entry.sector;
		if(entry.type == 'D')
			Walk(reader, absSector, depth + 1);
		else if(entry.size <= 0x100000)
			reader.ReadFile(absSector, entry.size);
	}
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	if(size < 1) return -1;
	uint32 rootSector = data[0];
	// Reader contract (NamcoSys147NANDReader.cpp ReadSector: assert(readAmount == m_dataSize)): a NAND
	// image holds every sector it is asked for, and the CLI's first read is the root directory sector,
	// so an input too short to hold it is not a NAND image. Sectors the image itself points to are not
	// checked: an out-of-image one fails upstream's assert, which is a finding.
	if(size - 1 < static_cast<size_t>(rootSector) * 0x840 + 0x800) return -1;
	Framework::CPtrStream stream(data + 1, size - 1);
	g_entries = 0;
	try
	{
		Namco::CSys147NANDReader reader(stream, rootSector);
		Walk(reader, 0, 0);
	}
	catch(const std::exception&)
	{
	}
	return 0;
}
