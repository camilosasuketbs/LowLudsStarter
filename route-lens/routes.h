#pragma once

namespace route_lens {
   struct Link {
      char href[256]{};
      char target[272]{};
      int line{};
      bool found{};
   };
   struct Report {
      Link links[256]{};
      int count{}, missing{}, skipped{};
      const char *error{};
   };
   void scan(Report& report);
}
