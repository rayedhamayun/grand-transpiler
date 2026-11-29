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
    static int sum(Object t) {
        if (t == null) {
            return 0;
        }
        return ((Tree) t).value + sum(((Tree) t).left) + sum(((Tree) t).right);
    }

    static int depth(Object t) {
        if (t == null) {
            return 0;
        }
        int l = depth(((Tree) t).left);
        int r = depth(((Tree) t).right);
        return 1 + (l > r ? l : r);
    }

    public static void run() {
        Tree tree = new Tree(1, new Tree(2, new Tree(4, null, null), null), new Tree(3, null, null));
        System.out.println(sum(tree));
        System.out.println(depth(tree));
    }
}
