#pragma once
#ifndef TREE_H
#define TREE_H

#include <iostream>

using namespace std;

template <typename DataType>
class SplayTree
{
public:
    SplayTree();
    ~SplayTree();

    bool empty() const;
    bool search(const DataType& item);
    void insert(const DataType& item);
    void remove(const DataType& item);
    void inorder(ostream& out) const;

private:
    class SplayNode
    {
    public:
        DataType data;
        SplayNode* left;
        SplayNode* right;

        SplayNode(const DataType& item)
            : data(item), left(0), right(0)
        {
        }
    };

    typedef SplayNode* SplayNodePtr;

    SplayNodePtr myRoot;

    void destroyTree(SplayNodePtr& subtree);

    void inorderAux(ostream& out,
        SplayNodePtr subtree) const;

    SplayNodePtr leftRotate(SplayNodePtr& locptr);
    SplayNodePtr rightRotate(SplayNodePtr& locptr);

    SplayNodePtr splay(
        const DataType& item,
        SplayNodePtr& locptr);
};

#include "Tree.cpp"

#endif
#include "Tree.h"
#include <iostream>
using namespace std;

// Constructor
template <typename DataType>
SplayTree<DataType>::SplayTree()
    : myRoot(0)
{
}

// Destructor
template <typename DataType>
SplayTree<DataType>::~SplayTree()
{
    destroyTree(myRoot);
}

// Destroy Tree
template <typename DataType>
void SplayTree<DataType>::destroyTree(SplayNodePtr& subtree)
{
    if (subtree != 0)
    {
        destroyTree(subtree->left);
        destroyTree(subtree->right);

        delete subtree;
        subtree = 0;
    }
}

// Empty
template <typename DataType>
bool SplayTree<DataType>::empty() const
{
    return myRoot == 0;
}

// Search
template <typename DataType>
bool SplayTree<DataType>::search(const DataType& item)
{
    myRoot = splay(item, myRoot);

    return myRoot != 0 && myRoot->data == item;
}

// Insert
template <typename DataType>
void SplayTree<DataType>::insert(const DataType& item)
{
    if (myRoot == 0)
    {
        myRoot = new SplayNode(item);
        return;
    }

    myRoot = splay(item, myRoot);

    if (myRoot->data == item)
    {
        cerr << "Item already in the tree\n";
        return;
    }

    SplayNodePtr newNode = new SplayNode(item);

    if (item < myRoot->data)
    {
        newNode->left = myRoot->left;
        newNode->right = myRoot;

        myRoot->left = 0;
    }
    else
    {
        newNode->right = myRoot->right;
        newNode->left = myRoot;

        myRoot->right = 0;
    }

    myRoot = newNode;
}

// Remove
template <typename DataType>
void SplayTree<DataType>::remove(const DataType& item)
{
    if (myRoot == 0)
    {
        cerr << "Tree is empty\n";
        return;
    }

    myRoot = splay(item, myRoot);

    if (myRoot->data != item)
    {
        cerr << "Item not found; deletion failed\n";
        return;
    }

    SplayNodePtr temp = myRoot;

    if (myRoot->left == 0)
    {
        myRoot = myRoot->right;
    }
    else
    {
        SplayNodePtr rightSubtree = myRoot->right;

        myRoot = splay(item, myRoot->left);

        myRoot->right = rightSubtree;
    }

    delete temp;
}

// Inorder
template <typename DataType>
void SplayTree<DataType>::inorder(ostream& out) const
{
    inorderAux(out, myRoot);
}

template <typename DataType>
void SplayTree<DataType>::inorderAux(
    ostream& out, SplayNodePtr subtree) const
{
    if (subtree != 0)
    {
        inorderAux(out, subtree->left);

        out << subtree->data << " ";

        inorderAux(out, subtree->right);
    }
}

// Left Rotation
template <typename DataType>
typename SplayTree<DataType>::SplayNodePtr
SplayTree<DataType>::leftRotate(SplayNodePtr& locptr)
{
    SplayNodePtr temp = locptr->right;

    locptr->right = temp->left;
    temp->left = locptr;

    return temp;
}

// Right Rotation
template <typename DataType>
typename SplayTree<DataType>::SplayNodePtr
SplayTree<DataType>::rightRotate(SplayNodePtr& locptr)
{
    SplayNodePtr temp = locptr->left;

    locptr->left = temp->right;
    temp->right = locptr;

    return temp;
}

// Splay
template <typename DataType>
typename SplayTree<DataType>::SplayNodePtr
SplayTree<DataType>::splay(
    const DataType& item,
    SplayNodePtr& locptr)
{
    if (locptr == 0 || locptr->data == item)
        return locptr;

    // Item is in left subtree
    if (item < locptr->data)
    {
        if (locptr->left == 0)
            return locptr;

        // Zig-Zig
        if (item < locptr->left->data)
        {
            locptr->left->left =
                splay(item, locptr->left->left);

            locptr = rightRotate(locptr);
        }

        // Zig-Zag
        else if (locptr->left->data < item)
        {
            locptr->left->right =
                splay(item, locptr->left->right);

            if (locptr->left->right != 0)
                locptr->left =
                leftRotate(locptr->left);
        }

        // Final rotation
        if (locptr->left != 0)
            locptr = rightRotate(locptr);

        return locptr;
    }

    // Item is in right subtree
    else
    {
        if (locptr->right == 0)
            return locptr;

        // Zig-Zag
        if (item < locptr->right->data)
        {
            locptr->right->left =
                splay(item, locptr->right->left);

            if (locptr->right->left != 0)
                locptr->right =
                rightRotate(locptr->right);
        }

        // Zig-Zig
        else if (locptr->right->data < item)
        {
            locptr->right->right =
                splay(item, locptr->right->right);

            locptr = leftRotate(locptr);
        }

        // Final rotation
        if (locptr->right != 0)
            locptr = leftRotate(locptr);

        return locptr;
    }
}