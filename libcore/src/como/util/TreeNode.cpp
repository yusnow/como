//=========================================================================
// Copyright (C) 2018 The C++ Component Model(COMO) Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//=========================================================================

#include "como/util/TreeNode.h"
#include <como/util/ElementEquals.h>

namespace como {
namespace util {

extern const InterfaceID IID_ITreeNode = {
    {0x2b2b51d9, 0xc2c4, 0x4312, 0x8a06, {0x67, 0xde, 0x1c, 0x1f, 0x75, 0x4b}}, &CID_libcore};

COMO_INTERFACE_IMPL_1(TreeNode, LinkedHashMap::LinkedHashMapEntry, ITreeNode);

TreeNode::TreeNode(
    /* [in] */ Integer hash,
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* val,
    /* [in] */ Node* next)
    : LinkedHashMap::LinkedHashMapEntry(hash, key, val, next)
{
}

AutoPtr<TreeNode> TreeNode::Root()
{
    for (TreeNode *r = this, *p;;) {
        if (p = r->mParent, nullptr == p) {
            return r;
        }
        r = p;
    }
}

void TreeNode::MoveRootToFront(
    /* [in] */ Array<Node*>& tab,
    /* [in] */ TreeNode* root)
{
    Integer n;
    if (nullptr != root && !tab.IsNull() && (n = tab.GetLength(), n > 0)) {
        Integer index = (n - 1) & root->mHash;
        AutoPtr<TreeNode> first = (TreeNode*)tab[index];
        if (root != first) {
            AutoPtr<Node> rn;
            // The slot takes over root; the reference it held on `first` is
            // given back at the end of this block.
            root->AddRef();
            tab.Set(index, root);
            AutoPtr<TreeNode> rp = root->mPrev;
            if (rn = root->mNext, nullptr != rn) {
                ((TreeNode*)rn.Get())->mPrev = rp;
            }
            if (nullptr != rp) {
                rp->mNext = rn;
            }
            if (nullptr != first) {
                first->mPrev = root;
            }
            root->mNext = first;
            root->mPrev = nullptr;
            // The slot no longer holds `first`; root->mNext does now.
            if (nullptr != first) {
                first->Release();
            }
        }
        CHECK(CheckInvariants(root));
    }
}

ECode TreeNode::Find(
    /* [in] */ Integer h,
    /* [in] */ IInterface* k,
    /* [in] */ Boolean compare,
    /* [out] */ AutoPtr<TreeNode>& node)
{
    node = nullptr;

    TreeNode* p = this;
    do {
        Integer ph, dir;
        IInterface* pk;
        TreeNode* pl = p->mLeft;
        TreeNode* pr = p->mRight;
        AutoPtr<TreeNode> q;

        if (ph = p->mHash, ph > h) {
            p = pl;
        } else if (ph < h) {
            p = pr;
        } else {
            // What the key's own equals refuses comes out of the walk (B205).
            pk = p->mKey;
            Boolean keySame = false;
            FAIL_RETURN(ElementEquals(k, pk, keySame));
            if (keySame) {
                node = p;
                return NOERROR;
            }
            if (nullptr == pl) {
                p = pr;
            } else if (nullptr == pr) {
                p = pl;
            } else if (compare && (dir = HashMap::CompareComparables(k, pk), dir != 0)) {
                p = dir < 0 ? pl : pr;
            } else {
                FAIL_RETURN(pr->Find(h, k, compare, q));
                if (nullptr != q) {
                    node = q;
                    return NOERROR;
                }
                p = pl;
            }
        }
    } while (nullptr != p);
    return NOERROR;
}

ECode TreeNode::GetTreeNode(
    /* [in] */ Integer h,
    /* [in] */ IInterface* k,
    /* [out] */ AutoPtr<TreeNode>& node)
{
    AutoPtr<TreeNode> root = nullptr != mParent ? Root() : AutoPtr<TreeNode>(this);
    // `compare` asks Find() to order the keys with IComparable. Without it
    // every lookup in a bin that holds several keys of one hash walks the
    // whole right subtree before it answers, which makes the bin a list.
    return root->Find(h, k, true, node);
}

Integer TreeNode::TieBreakOrder(
    /* [in] */ IInterface* a,
    /* [in] */ IInterface* b)
{
    Integer d = 0;
    String aKlsName, bKlsName;
    if (nullptr == a || nullptr == b ||
        (aKlsName = Object::GetCoclassName(a), bKlsName = Object::GetCoclassName(b),
         d = aKlsName.Compare(bKlsName), 0 == d)) {
        d = Object::GetHashCode(a) <= Object::GetHashCode(b) ? -1 : 1;
    }
    return d;
}

void TreeNode::Treeify(
    /* [in] */ Array<Node*>& tab)
{
    AutoPtr<TreeNode> root;
    for (TreeNode *x = this, *next; nullptr != x; x = next) {
        next = (TreeNode*)x->mNext.Get();
        x->mLeft = x->mRight = nullptr;
        if (nullptr == root) {
            x->mParent = nullptr;
            x->mRed = false;
            root = x;
        } else {
            IInterface* k = x->mKey;
            Integer h = x->mHash;
            IComparable* kc = nullptr;
            for (TreeNode* p = root;;) {
                Integer dir, ph;
                IInterface* pk = p->mKey;
                if (ph = p->mHash, ph > h) {
                    dir = -1;
                } else if (ph < h) {
                    dir = 1;
                } else if ((nullptr == kc && (kc = IComparable::Probe(k), nullptr == kc)) ||
                           (dir = HashMap::CompareComparables(k, pk), dir == 0)) {
                    dir = TieBreakOrder(k, pk);
                }

                TreeNode* xp = p;
                if (p = (dir <= 0) ? p->mLeft : p->mRight, nullptr == p) {
                    x->mParent = xp;
                    if (dir <= 0) {
                        xp->mLeft = x;
                    } else {
                        xp->mRight = x;
                    }
                    root = BalanceInsertion(root, x);
                    break;
                }
            }
        }
    }
    MoveRootToFront(tab, root);
}

AutoPtr<HashMap::Node> TreeNode::Untreeify(
    /* [in] */ HashMap* map)
{
    AutoPtr<Node> hd;
    Node* tl = nullptr;
    for (Node* q = this; nullptr != q; q = q->mNext) {
        AutoPtr<Node> p = map->ReplacementNode(q, nullptr);
        if (nullptr == tl) {
            hd = p;
        } else {
            tl->mNext = p;
        }
        tl = p;
    }
    return hd;
}

ECode TreeNode::PutTreeVal(
    /* [in] */ HashMap* map,
    /* [in] */ Array<Node*>& tab,
    /* [in] */ Integer h,
    /* [in] */ IInterface* k,
    /* [in] */ IInterface* v,
    /* [out] */ AutoPtr<TreeNode>& node)
{
    node = nullptr;

    IComparable* kc = nullptr;
    Boolean searched = false;
    AutoPtr<TreeNode> root = (nullptr != mParent) ? Root() : AutoPtr<TreeNode>(this);
    for (TreeNode* p = root;;) {
        Integer dir, ph;
        IInterface* pk;
        if (ph = p->mHash, ph > h) {
            dir = -1;
        } else if (ph < h) {
            dir = 1;
        } else {
            // What the key's own equals refuses comes out of the walk (B205).
            pk = p->mKey;
            Boolean keySame = false;
            FAIL_RETURN(ElementEquals(k, pk, keySame));
            if (keySame) {
                node = p;
                return NOERROR;
            }
            if ((nullptr == kc && (kc = IComparable::Probe(k), nullptr == kc)) ||
                (dir = HashMap::CompareComparables(k, pk), dir == 0)) {
                if (!searched) {
                    TreeNode* ch;
                    AutoPtr<TreeNode> q;
                    searched = true;
                    if (ch = p->mLeft, nullptr != ch) {
                        FAIL_RETURN(ch->Find(h, k, kc, q));
                    }
                    if (nullptr == q && (ch = p->mRight, nullptr != ch)) {
                        FAIL_RETURN(ch->Find(h, k, kc, q));
                    }
                    if (nullptr != q) {
                        node = q;
                        return NOERROR;
                    }
                }
                dir = TieBreakOrder(k, pk);
            }
        }

        TreeNode* xp = p;
        if (p = (dir <= 0) ? p->mLeft : p->mRight, nullptr == p) {
            Node* xpn = xp->mNext;
            AutoPtr<TreeNode> x = map->NewTreeNode(h, k, v, xpn);
            if (dir <= 0) {
                xp->mLeft = x;
            } else {
                xp->mRight = x;
            }
            xp->mNext = x;
            x->mParent = x->mPrev = xp;
            if (nullptr != xpn) {
                ((TreeNode*)xpn)->mPrev = x;
            }
            MoveRootToFront(tab, BalanceInsertion(root, x));
            return NOERROR;
        }
    }

    return NOERROR;
}

void TreeNode::RemoveTreeNode(
    /* [in] */ HashMap* map,
    /* [in] */ Array<Node*>& tab,
    /* [in] */ Boolean movable)
{
    Integer n;
    if (tab.IsNull() || (n = tab.GetLength(), n == 0)) {
        return;
    }
    Integer index = (n - 1) & mHash;
    TreeNode* first = (TreeNode*)tab[index];
    AutoPtr<TreeNode> root = first;
    TreeNode* rl;
    TreeNode* succ = (TreeNode*)mNext.Get();
    TreeNode* pred = mPrev;
    if (nullptr == pred) {
        first = succ;
        if (nullptr != first) {
            // The slot takes over this node, so it needs the reference the
            // slot used to hold on `this`.
            first->AddRef();
        }
        tab.Set(index, first);
    } else {
        // AutoPtr assignment moves the chain reference off `this`.
        pred->mNext = succ;
    }
    if (nullptr != succ) {
        succ->mPrev = pred;
    }
    if (nullptr == first) {
        // Only a node that was the slot's head carries the slot's reference.
        if (nullptr == pred) {
            Release();
        }
        return;
    }
    if (nullptr != root->mParent) {
        root = root->Root();
    }
    if (nullptr == root || nullptr == root->mRight || (rl = root->mLeft, nullptr == rl) ||
        nullptr == rl->mLeft) {
        tab.Set(index, first->Untreeify(map));  // too small
        if (nullptr == pred) {                  // only the slot's head holds it
            Release();
        }
        return;
    }
    TreeNode* p = this;
    TreeNode* pl = mLeft;
    TreeNode* pr = mRight;
    TreeNode* replacement;
    if (nullptr != pl && nullptr != pr) {
        TreeNode *s = pr, *sl;
        while (sl = s->mLeft, nullptr != sl) {  // find successor
            s = sl;
        }
        Boolean c = s->mRed;
        s->mRed = p->mRed;
        p->mRed = c;  // swap colors
        TreeNode* sr = s->mRight;
        TreeNode* pp = p->mParent;
        if (s == pr) {  // p was s's direct parent
            p->mParent = s;
            s->mRight = p;
        } else {
            TreeNode* sp = s->mParent;
            if (p->mParent = sp, nullptr != p->mParent) {
                if (s == sp->mLeft) {
                    sp->mLeft = p;
                } else {
                    sp->mRight = p;
                }
            }
            if (s->mRight = pr, nullptr != s->mRight) {
                pr->mParent = s;
            }
        }
        p->mLeft = nullptr;
        if (p->mRight = sr, nullptr != p->mRight) {
            sr->mParent = p;
        }
        if (s->mLeft = pl, nullptr != s->mLeft) {
            pl->mParent = s;
        }
        if (s->mParent = pp, nullptr == s->mParent) {
            root = s;
        } else if (p == pp->mLeft) {
            pp->mLeft = s;
        } else {
            pp->mRight = s;
        }
        if (nullptr != sr) {
            replacement = sr;
        } else {
            replacement = p;
        }
    } else if (nullptr != pl) {
        replacement = pl;
    } else if (nullptr != pr) {
        replacement = pr;
    } else {
        replacement = p;
    }
    if (replacement != p) {
        TreeNode* pp = replacement->mParent = p->mParent;
        if (nullptr == pp) {
            root = replacement;
        } else if (p == pp->mLeft) {
            pp->mLeft = replacement;
        } else {
            pp->mRight = replacement;
        }
        p->mLeft = p->mRight = p->mParent = nullptr;
    }

    AutoPtr<TreeNode> r = p->mRed ? root : BalanceDeletion(root, replacement);

    if (replacement == p) {  // detach
        TreeNode* pp = p->mParent;
        p->mParent = nullptr;
        if (nullptr != pp) {
            if (p == pp->mLeft) {
                pp->mLeft = nullptr;
            } else if (p == pp->mRight) {
                pp->mRight = nullptr;
            }
        }
    }
    if (movable) {
        MoveRootToFront(tab, r);
    }

    // The slot holds a reference on its head only. When this node was that head
    // the slot's reference is handed back here; a node in the middle of the
    // chain never had one -- `pred->mNext = succ` already dropped the chain's.
    // Either way the caller's AutoPtr keeps the node alive for the rest of
    // RemoveNode.
    if (nullptr == pred) {
        Release();
    }
}

void TreeNode::Split(
    /* [in] */ HashMap* map,
    /* [in] */ Array<Node*>& tab,
    /* [in] */ Integer index,
    /* [in] */ Integer bit)
{
    TreeNode* b = this;
    // Relink into lo and hi lists, preserving order
    AutoPtr<TreeNode> loHead;
    TreeNode* loTail = nullptr;
    AutoPtr<TreeNode> hiHead;
    TreeNode* hiTail = nullptr;
    Integer lc = 0, hc = 0;
    for (AutoPtr<TreeNode> e = b, next; nullptr != e; e = next) {
        next = (TreeNode*)e->mNext.Get();
        e->mNext = nullptr;
        if ((e->mHash & bit) == 0) {
            if (e->mPrev = loTail, nullptr == e->mPrev) {
                loHead = e;
            } else {
                loTail->mNext = e;
            }
            loTail = e;
            ++lc;
        } else {
            if (e->mPrev = hiTail, nullptr == e->mPrev) {
                hiHead = e;
            } else {
                hiTail->mNext = e;
            }
            hiTail = e;
            ++hc;
        }
    }

    if (nullptr != loHead) {
        if (lc <= HashMap::UNTREEIFY_THRESHOLD) {
            tab.Set(index, loHead->Untreeify(map));
        } else {
            tab.Set(index, loHead);
            if (nullptr != hiHead) {  // (else is already treeified)
                loHead->Treeify(tab);
            }
        }
    }
    if (nullptr != hiHead) {
        if (hc <= HashMap::UNTREEIFY_THRESHOLD) {
            tab.Set(index + bit, hiHead->Untreeify(map));
        } else {
            tab.Set(index + bit, hiHead);
            if (nullptr != loHead) {
                hiHead->Treeify(tab);
            }
        }
    }
}

AutoPtr<TreeNode> TreeNode::RotateLeft(
    /* [in] */ TreeNode* root,
    /* [in] */ TreeNode* p)
{
    TreeNode *r, *pp, *rl;
    if (nullptr != p && (r = p->mRight, nullptr != r)) {
        if (rl = p->mRight = r->mLeft, nullptr != rl) {
            rl->mParent = p;
        }
        if (pp = r->mParent = p->mParent, nullptr == pp) {
            root = r;
            root->mRed = false;
        } else if (pp->mLeft == p) {
            pp->mLeft = r;
        } else {
            pp->mRight = r;
        }
        r->mLeft = p;
        p->mParent = r;
    }
    return root;
}

AutoPtr<TreeNode> TreeNode::RotateRight(
    /* [in] */ TreeNode* root,
    /* [in] */ TreeNode* p)
{
    TreeNode *l, *pp, *lr;
    if (nullptr != p && (l = p->mLeft, nullptr != l)) {
        if (lr = p->mLeft = l->mRight, nullptr != lr) {
            lr->mParent = p;
        }
        if (pp = l->mParent = p->mParent, nullptr == pp) {
            root = l;
            root->mRed = false;
        } else if (pp->mRight == p) {
            pp->mRight = l;
        } else {
            pp->mLeft = l;
        }
        l->mRight = p;
        p->mParent = l;
    }
    return root;
}

AutoPtr<TreeNode> TreeNode::BalanceInsertion(
    /* [in] */ TreeNode* root,
    /* [in] */ TreeNode* x)
{
    x->mRed = true;
    for (TreeNode *xp, *xpp, *xppl, *xppr;;) {
        if (xp = x->mParent, nullptr == xp) {
            x->mRed = false;
            return x;
        } else if (!xp->mRed || (xpp = xp->mParent, nullptr == xpp)) {
            return root;
        }
        if (xppl = xpp->mLeft, xp == xppl) {
            if ((xppr = xpp->mRight, nullptr != xppr) && xppr->mRed) {
                xppr->mRed = false;
                xp->mRed = false;
                xpp->mRed = true;
                x = xpp;
            } else {
                if (x == xp->mRight) {
                    root = RotateLeft(root, x = xp);
                    xpp = nullptr == (xp = x->mParent) ? nullptr : xp->mParent;
                }
                if (nullptr != xp) {
                    xp->mRed = false;
                    if (nullptr != xpp) {
                        xpp->mRed = true;
                        root = RotateRight(root, xpp);
                    }
                }
            }
        } else {
            if (nullptr != xppl && xppl->mRed) {
                xppl->mRed = false;
                xp->mRed = false;
                xpp->mRed = true;
                x = xpp;
            } else {
                if (x == xp->mLeft) {
                    root = RotateRight(root, x = xp);
                    xpp = nullptr == (xp = x->mParent) ? nullptr : xp->mParent;
                }
                if (nullptr != xp) {
                    xp->mRed = false;
                    if (nullptr != xpp) {
                        xpp->mRed = true;
                        root = RotateLeft(root, xpp);
                    }
                }
            }
        }
    }
}

AutoPtr<TreeNode> TreeNode::BalanceDeletion(
    /* [in] */ TreeNode* root,
    /* [in] */ TreeNode* x)
{
    for (TreeNode *xp, *xpl, *xpr;;) {
        if (nullptr == x || x == root) {
            return root;
        } else if (xp = x->mParent, nullptr == xp) {
            x->mRed = false;
            return x;
        } else if (x->mRed) {
            x->mRed = false;
            return root;
        } else if (xpl = xp->mLeft, xpl == x) {
            if ((xpr = xp->mRight, nullptr != xpr) && xpr->mRed) {
                xpr->mRed = false;
                xp->mRed = true;
                root = RotateLeft(root, xp);
                xpr = nullptr == (xp = x->mParent) ? nullptr : xp->mRight;
            }
            if (nullptr == xpr) {
                x = xp;
            } else {
                TreeNode *sl = xpr->mLeft, *sr = xpr->mRight;
                if ((nullptr == sr || !sr->mRed) && (nullptr == sl || !sl->mRed)) {
                    xpr->mRed = true;
                    x = xp;
                } else {
                    if (nullptr == sr || !sr->mRed) {
                        if (nullptr != sl) {
                            sl->mRed = false;
                        }
                        xpr->mRed = true;
                        root = RotateRight(root, xpr);
                        xpr = nullptr == (xp = x->mParent) ? nullptr : xp->mRight;
                    }
                    if (nullptr != xpr) {
                        xpr->mRed = (nullptr == xp) ? false : xp->mRed;
                        if (nullptr != (sr = xpr->mRight))
                            sr->mRed = false;
                    }
                    if (nullptr != xp) {
                        xp->mRed = false;
                        root = RotateLeft(root, xp);
                    }
                    x = root;
                }
            }
        } else {  // symmetric
            if (nullptr != xpl && xpl->mRed) {
                xpl->mRed = false;
                xp->mRed = true;
                root = RotateRight(root, xp);
                xpl = nullptr == (xp = x->mParent) ? nullptr : xp->mLeft;
            }
            if (nullptr == xpl) {
                x = xp;
            } else {
                TreeNode *sl = xpl->mLeft, *sr = xpl->mRight;
                if ((nullptr == sl || !sl->mRed) && (nullptr == sr || !sr->mRed)) {
                    xpl->mRed = true;
                    x = xp;
                } else {
                    if (nullptr == sl || !sl->mRed) {
                        if (nullptr != sr) {
                            sr->mRed = false;
                        }
                        xpl->mRed = true;
                        root = RotateLeft(root, xpl);
                        xpl = nullptr == (xp = x->mParent) ? nullptr : xp->mLeft;
                    }
                    if (nullptr != xpl) {
                        xpl->mRed = (nullptr == xp) ? false : xp->mRed;
                        if (sl = xpl->mLeft, nullptr != sl) {
                            sl->mRed = false;
                        }
                    }
                    if (nullptr != xp) {
                        xp->mRed = false;
                        root = RotateRight(root, xp);
                    }
                    x = root;
                }
            }
        }
    }
}

Boolean TreeNode::CheckInvariants(
    /* [in] */ TreeNode* t)
{
    TreeNode *tp = t->mParent, *tl = t->mLeft, *tr = t->mRight, *tb = t->mPrev,
             *tn = (TreeNode*)t->mNext.Get();
    if (nullptr != tb && t != tb->mNext) {
        return false;
    }
    if (nullptr != tn && t != tn->mPrev) {
        return false;
    }
    if (nullptr != tp && t != tp->mLeft && t != tp->mRight) {
        return false;
    }
    if (nullptr != tl && (t != tl->mParent || tl->mHash > t->mHash)) {
        return false;
    }
    if (nullptr != tr && (t != tr->mParent || tr->mHash < t->mHash)) {
        return false;
    }
    if (t->mRed && nullptr != tl && tl->mRed && nullptr != tr && tr->mRed) {
        return false;
    }
    if (nullptr != tl && !CheckInvariants(tl)) {
        return false;
    }
    if (nullptr != tr && !CheckInvariants(tr)) {
        return false;
    }
    return true;
}

}  // namespace util
}  // namespace como
