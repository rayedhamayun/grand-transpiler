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
    static String process(Object v) {
        if (v instanceof Point) {
            int total = ((Point) v).sum();
            v = "was point";
            return v + " " + total;
        }
        return "kept " + v;
    }

    public static void run() {
        System.out.println(process(new Point(2, 8)));
        System.out.println(process(4));
    }
}
