class Box {
    int value;

    Box(int value) {
        this.value = value;
    }
}

class Pair {
    Box left;
    Box right;

    Pair(Box left, Box right) {
        this.left = left;
        this.right = right;
    }

    void swap() {
        Box t = left;
        left = right;
        right = t;
    }
}

public class Prog {
    public static void run() {
        Box shared = new Box(1);
        Pair p = new Pair(shared, shared);
        Pair q = new Pair(shared, new Box(1));
        p.left.value = 5;
        System.out.println(p.right.value + " " + q.left.value + " " + q.right.value);
        System.out.println((p.left == p.right ? "same" : "diff") + " " + (q.left == q.right ? "same" : "diff"));
        q.swap();
        q.left.value = 9;
        System.out.println(shared.value + " " + q.right.value + " " + (q.right == shared ? "shared" : "other"));
        Box walker = q.left;
        walker = q.right;
        walker.value += 100;
        System.out.println(p.left.value + " " + q.left.value);
    }
}
