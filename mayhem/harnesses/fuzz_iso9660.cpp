// Disc image (ISO / raw BIN) -> COpticalMedia::CreateAuto -> CISO9660 file system, as Play! does
// when a user opens a disc (DiskUtils::CreateOpticalMediaFromPath for .iso, then reading SYSTEM.CNF).
#include <cstdint>
#include <memory>
#include <stdexcept>
#include "PtrStream.h"
#include "OpticalMedia.h"
#include "DiskUtils.h"
#include "ISO9660/ISO9660.h"
#include "ISO9660/DirectoryRecord.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	try
	{
		auto stream = std::make_shared<Framework::CPtrStream>(data, size);
		auto media = COpticalMedia::CreateAuto(stream);
		if(!media) return 0;
		media->GetTrackCount();
		auto fs = media->GetFileSystem();
		if(!fs) return 0;
		std::unique_ptr<Framework::CStream> cnf(fs->Open("SYSTEM.CNF;1"));
		if(cnf)
		{
			auto config = DiskUtils::ParseSystemConfigFile(cnf.get());
			(void)config;
		}
		std::unique_ptr<Framework::CStream> dir(fs->OpenDirectory("/"));
		if(dir)
		{
			uint8_t buf[256];
			dir->Read(buf, sizeof(buf));
		}
		ISO9660::CDirectoryRecord record;
		fs->GetFileRecord(&record, "/SLUS_000.00;1");
		std::unique_ptr<Framework::CStream> file(fs->Open("/DATA/FILE.BIN;1"));
		if(file)
		{
			uint8_t buf[4096];
			file->Seek(0, Framework::STREAM_SEEK_END);
			file->Seek(0, Framework::STREAM_SEEK_SET);
			file->Read(buf, sizeof(buf));
		}
	}
	catch(const std::exception&)
	{
	}
	return 0;
}
