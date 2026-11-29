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
    public static int read(Root root) {
        return root.child().child().value;
    }

    public static void run() {
        System.out.println(new Root().child().child().value);
    }
}
