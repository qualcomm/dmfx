//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#ifndef DM_CONFIG_DMFX_CONTEXT_H
#define DM_CONFIG_DMFX_CONTEXT_H

#include <string>

namespace DMFX {
typedef enum Kind {
  Default,
  PieSlice,
  TableItem,
  TreeItem,
  ToolBar
} ContextKind;

class DMFXContext {
public:
  DMFXContext() {}

  static DMFXContext &defaultContext();

  virtual std::string getContextInfo() { return "Default Context"; };

  static void deleteDefaultContext();

  virtual const Kind getKind() const { return Kind::Default; }

  virtual ~DMFXContext() {}

private:
  static DMFXContext *DefaultDMFXContext;
};
} // Namespace DMFX
#endif
