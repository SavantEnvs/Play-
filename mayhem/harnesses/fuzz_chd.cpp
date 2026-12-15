// CHD disc image (MAME compressed hunks; libchdr) -> CChdCdImageStream, as DiskUtils opens a .chd.
#include <cstdint>
#include <memory>
#include <stdexcept>
#include "PtrStream.h"
#include "discimages/ChdCdImageStream.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	try
	{
		CChdCdImageStream stream(std::make_unique<Framework::CPtrStream>(data, size));
		stream.GetDataType();
		const auto& tracks = stream.GetTracks();
		(void)tracks;
		uint8_t buf[0x4000];
		stream.Seek(0, Framework::STREAM_SEEK_SET);
		stream.Read(buf, sizeof(buf));
		stream.Seek(0x8000, Framework::STREAM_SEEK_SET);
		stream.Read(buf, 0x800);
		stream.IsEOF();
	}
	catch(const std::exception&)
	{
	}
	return 0;
}
