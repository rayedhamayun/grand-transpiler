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
    static String reset(Object v) {
        if (v instanceof Point) {
            ((Point) v).x = 10;
            return "point now " + ((Point) v).sum();
        }
        return "left " + v;
    }

    public static void run() {
        System.out.println(reset(new Point(1, 2)));
        System.out.println(reset("text"));
    }
}
