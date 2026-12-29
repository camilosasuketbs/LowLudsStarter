#include "routes.h"
#include <filesystem>
#include <fstream>
#include <string>
#include <regex>
#include <cstdlib>
#include <cstring>
#include <algorithm>

namespace route_lens {
   namespace fs = std::filesystem;

   // Only inspect simple root-relative paths below the selected document root.
   static bool localPath(const std::string& path) {
      if (path.empty() || path[0]!='/' || path.size()>245 ||
          path.find("//")!=std::string::npos ||
          path.find_first_not_of("/abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.-")!=std::string::npos)
         return false;
      for (auto& part : fs::path(path).relative_path())
         if (part==".." || part=="." || (!part.empty() && part.native().back()==L'.')) return false;
      return true;
   }

   void scan(Report& report) {
      report.count=report.missing=report.skipped=0;
      report.error=nullptr;
      try {
         const auto env=_wgetenv(L"ROUTE_ROOT");
         const auto prefix=std::getenv("ROUTE_ORIGIN");
         const std::string origin=prefix?prefix:"";
         const fs::path root=env ? env : L"sample";
         std::ifstream in(root / "index.ds",std::ios::binary);
         if(!in) {report.error="Cannot open index.ds";return;}
         std::string source(1024*1024+1,0);
         in.read(source.data(),source.size());
         if(in.bad() || in.gcount()>1024*1024){report.error="Read error or file over 1 MB";return;}
         source.resize(size_t(in.gcount()));
         // Blank comments and script blocks without changing line numbers.
         for(size_t i=0;i<source.size();) {
            bool comment=source.compare(i,4,"<!--")==0;
            if(!comment && source.compare(i,2,"<?")!=0){++i;continue;}
            auto end=source.find(comment?"-->":"?>",i);
            if(end==source.npos)end=source.size();else end+=comment?3:2;
            while(i<end){if(source[i]!='\n')source[i]=' ';++i;}
         }
         static const std::regex href(R"re(\shref\s{0,64}=\s{0,64}(["'])([^"'<>]{1,1024})\1)re",std::regex::icase);
         size_t last=0;
         int line=1;
         for(std::sregex_iterator it(source.begin(),source.end(),href),end;it!=end;++it){
            // Exclude stylesheet links and non-anchor attributes.
            auto offset=size_t(it->position());
            auto tag=source.find_last_of("<>",offset);
            if(tag==source.npos || source[tag]!='<' ||
               (source[tag+1]!='a' && source[tag+1]!='A') ||
               source.find_first_of(" \r\n\t",tag+2)!=tag+2)continue;
            auto path=(*it)[2].str();
            if(!origin.empty() && path.starts_with(origin+"/"))path.erase(0,origin.size());
            path.resize(std::min(path.size(),path.find_first_of("?#")));
            if(!localPath(path)){report.skipped++;continue;}
            if(report.count==256){report.error="Showing first 256 links";break;}
            auto& link=report.links[report.count++];
            auto pos=size_t(it->position(2));
            line+=int(std::count(source.begin()+last,source.begin()+pos,'\n'));
            last=pos;
            link.line=line;
            strcpy_s(link.href,path.c_str());
            auto target=path.substr(1);
            if(path.back()=='/')target+="index.ds";
            else if(!fs::path(target).has_extension())target+="/index.ds";
            strcpy_s(link.target,target.c_str());
            std::error_code ec;
            link.found = fs::is_regular_file(root / target, ec);
            if(!link.found)++report.missing;
         }
      } catch (...) {report.error="Could not finish scan";}
   }
}


