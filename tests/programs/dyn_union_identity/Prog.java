class Point {
    int x;
    int y;

    Point(int x, int y) {
        this.x = x;
        this.y = y;
    }

    int sum() {
        return x + y;
    }
}

public class Prog {
    static String same(Object a, Object b) {
        return a.equals(b) ? "same" : "different";
    }

    public static void run() {
        Point p = new Point(1, 1);
        Point q = new Point(1, 1);
        System.out.println(same(p, p));
        System.out.println(same(p, q));
        System.out.println(same(p, 3));
        System.out.println(same(3, 3));
    }
}
