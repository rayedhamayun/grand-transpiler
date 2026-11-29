class Leaf {
    int value = 42;
}

class Branch {
    Leaf leaf = new Leaf();

    Leaf child() {
        return leaf;
    }
}

class Root {
    Branch branch = new Branch();

    Branch child() {
        return branch;
    }
}

public class Prog {
    public static void run() {
        Object root = new Root();
        System.out.println(((Root) root).child().child().value);
        Object branch = ((Root) root).child();
        ((Branch) branch).leaf.value = 7;
        System.out.println(((Root) root).branch.leaf.value);
    }
}
