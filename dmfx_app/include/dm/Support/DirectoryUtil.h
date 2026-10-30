//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_SUPPORT_DIRECTORYUTIL_H
#define DM_SUPPORT_DIRECTORYUTIL_H

#include <string>
#include <unordered_map>
#include <vector>

namespace DMFX {

// DirectoryUtil class to create directory structure from input file paths.
class DirectoryUtil {

public:
  // Input file node.
  struct Node {
    Node(std::string Str) { NodeName = Str; }
    void addNode(std::string Token, Node *N) {
      ChildStrToNodeMap[Token] = N;
      ChildNodes[N] = nullptr;
      NodeChildren.push_back(N);
    }
    std::unordered_map<std::string, Node *> &getNodeToStrMap() {
      return ChildStrToNodeMap;
    }
    Node *getNodeFromTokenStr(std::string token) {
      return ChildStrToNodeMap[token];
    }
    void setNodePath(std::string P) { NodePath = P; }
    std::string getNodePath() const { return NodePath; }
    const std::vector<Node *> &Nodes() const { return NodeChildren; }
    const std::string &Name() const { return NodeName; }

  private:
    std::string NodePath;
    std::unordered_map<Node *, Node *> ChildNodes;
    std::unordered_map<std::string, Node *> ChildStrToNodeMap;
    std::vector<Node *> NodeChildren;
    std::string NodeName;
  };

  DirectoryUtil();

  ~DirectoryUtil();

  void setBasePath(std::string basePath);

  std::string getNormalizedFilePath(std::string archive, std::string obj);
  // Returns relative path from BasePath
  std::string getRelativeFilePathFromBasePath(std::string realPath);

  Node *getRootNode(std::unordered_map<std::string, Node *> &N, std::string S) {
    return N[S];
  }

  // Tokenize file path.
  std::vector<std::string> tokenizeFilePath(const std::string &s,
                                            char seperator) const;

  Node *getDirectoryNodeTillPath(std::string path);

  const std::vector<Node *> &getNodeVector() const { return NodeVector; }

  std::vector<Node *> &getAllNodesVector() { return AllInputNodes; }

  Node *insertNode(std::string FilePath);

private:
  // All nodes, used for cleanup.
  std::vector<Node *> AllInputNodes;
  std::unordered_map<Node *, Node *> Root;
  std::unordered_map<std::string, Node *> RootStrToNodePath;
  // Vector containing directory parse tree.
  std::vector<Node *> NodeVector;
  std::string BasePath;
};

} // Namespace DMFX

#endif // DM_SUPPORT_DIRECTORYUTIL_H
