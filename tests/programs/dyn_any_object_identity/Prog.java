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
        return a == b ? "same" : "different";
    }

    public static void run() {
        Object a = new Point(1, 2);
        Object b = a;
        Object c = new Point(1, 2);
        System.out.println(same(a, b));
        System.out.println(same(a, c));
        ((Point) b).x = 10;
        System.out.println(((Point) a).x + " " + ((Point) c).x);
        System.out.println(a != c ? "not c" : "c");
    }
}
