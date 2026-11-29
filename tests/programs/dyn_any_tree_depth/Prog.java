class Tree {
    int value;
    Object left;
    Object right;

    Tree(int value, Object left, Object right) {
        this.value = value;
        this.left = left;
        this.right = right;
    }
}

public class Prog {
    static int depth(Object t) {
        if (t == null) {
            return 0;
        }
        int l = depth(((Tree) t).left);
        int r = depth(((Tree) t).right);
        return 1 + (l > r ? l : r);
    }

    static int sum(Object t) {
        return t == null ? 0 : ((Tree) t).value + sum(((Tree) t).left) + sum(((Tree) t).right);
    }

    static int leaves(Object t) {
        if (t == null) {
            return 0;
        }
        Tree tree = (Tree) t;
        if (tree.left == null && tree.right == null) {
            return 1;
        }
        return leaves(tree.left) + leaves(tree.right);
    }

    public static void run() {
        Tree t = new Tree(1, new Tree(2, new Tree(4, null, null), null), new Tree(3, new Tree(5, null, new Tree(6, null, null)), new Tree(7, null, null)));
        System.out.println(depth(t) + " " + sum(t) + " " + leaves(t));
        System.out.println(depth(t.right) + " " + sum(t.left) + " " + leaves(null));
    }
}
