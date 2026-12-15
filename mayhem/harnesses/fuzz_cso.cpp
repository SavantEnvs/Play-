// CSO / ZSO compressed ISO -> CCsoImageStream (header, index table, deflate/LZ4 frames).
#include <cstdint>
#include <memory>
#include <stdexcept>
#include "PtrStream.h"
#include "discimages/CsoImageStream.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	try
	{
		CCsoImageStream stream(std::make_unique<Framework::CPtrStream>(data, size));
		static uint8_t buf[0x10000];
		stream.Read(buf, sizeof(buf));
		stream.Seek(0, Framework::STREAM_SEEK_END);
		uint64_t total = stream.Tell();
		if(total != 0)
		{
			stream.Seek(total / 2, Framework::STREAM_SEEK_SET);
			stream.Read(buf, 0x1000);
		}
		stream.IsEOF();
	}
	catch(const std::exception&)
	{
	}
	return 0;
}
