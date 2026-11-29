using System;

class TreeNode
{
    public int key;
    public int count = 1;
    public TreeNode left = null;
    public TreeNode right = null;

    public TreeNode(int key)
    {
        this.key = key;
    }
}

class SearchTree
{
    public TreeNode root = null;
    public int size = 0;

    public SearchTree insert(int key)
    {
        if (root == null)
        {
            root = new TreeNode(key);
            size++;
            return this;
        }
        TreeNode at = root;
        while (true)
        {
            if (key == at.key)
            {
                at.count++;
                return this;
            }
            if (key < at.key)
            {
                if (at.left == null)
                {
                    at.left = new TreeNode(key);
                    break;
                }
                at = at.left;
            }
            else
            {
                if (at.right == null)
                {
                    at.right = new TreeNode(key);
                    break;
                }
                at = at.right;
            }
        }
        size++;
        return this;
    }

    public bool contains(int key)
    {
        TreeNode at = root;
        while (at != null)
        {
            if (key == at.key)
            {
                return true;
            }
            at = key < at.key ? at.left : at.right;
        }
        return false;
    }

    public int height(TreeNode n)
    {
        if (n == null)
        {
            return 0;
        }
        int l = height(n.left);
        int r = height(n.right);
        return 1 + (l > r ? l : r);
    }

    public string inorder(TreeNode n)
    {
        if (n == null)
        {
            return "";
        }
        return inorder(n.left) + n.key + (n.count > 1 ? "x" + n.count : "") + " " + inorder(n.right);
    }

    public int rangeSum(TreeNode n, int lo, int hi)
    {
        if (n == null)
        {
            return 0;
        }
        int sum = 0;
        if (n.key > lo)
        {
            sum += rangeSum(n.left, lo, hi);
        }
        if (n.key >= lo && n.key <= hi)
        {
            sum += n.key * n.count;
        }
        if (n.key < hi)
        {
            sum += rangeSum(n.right, lo, hi);
        }
        return sum;
    }

    public TreeNode removeFrom(TreeNode n, int key)
    {
        if (n == null)
        {
            return null;
        }
        if (key < n.key)
        {
            n.left = removeFrom(n.left, key);
            return n;
        }
        if (key > n.key)
        {
            n.right = removeFrom(n.right, key);
            return n;
        }
        if (n.left == null)
        {
            size--;
            return n.right;
        }
        if (n.right == null)
        {
            size--;
            return n.left;
        }
        TreeNode successor = n.right;
        while (successor.left != null)
        {
            successor = successor.left;
        }
        n.key = successor.key;
        n.count = successor.count;
        n.right = removeFrom(n.right, successor.key);
        return n;
    }

    public void remove(int key)
    {
        root = removeFrom(root, key);
    }

    public string extremes()
    {
        if (root == null)
        {
            return "empty";
        }
        TreeNode lo = root;
        while (lo.left != null)
        {
            lo = lo.left;
        }
        TreeNode hi = root;
        while (hi.right != null)
        {
            hi = hi.right;
        }
        return lo.key + ".." + hi.key;
    }
}

public class Prog
{
    static void report(SearchTree t)
    {
        Console.WriteLine(t.inorder(t.root) + "| size " + t.size + ", height " + t.height(t.root) + ", " + t.extremes());
    }

    public static void run()
    {
        SearchTree t = new SearchTree();
        t.insert(50).insert(30).insert(70).insert(20).insert(40).insert(60).insert(80).insert(30).insert(65).insert(10);
        report(t);
        Console.WriteLine((t.contains(65) ? "has 65" : "no 65") + ", " + (t.contains(66) ? "has 66" : "no 66"));
        Console.WriteLine(t.rangeSum(t.root, 25, 65) + " " + t.rangeSum(t.root, 0, 1000));
        t.remove(30);
        report(t);
        t.remove(50);
        report(t);
        t.remove(10);
        t.remove(99);
        report(t);
        SearchTree empty = new SearchTree();
        report(empty);
    }
}
