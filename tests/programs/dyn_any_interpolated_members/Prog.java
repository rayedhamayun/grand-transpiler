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
    public static void run() {
        Object p = new Point(3, 9);
        Object label = "pt";
        Point point = (Point) p;
        System.out.println(label + "(" + point.x + ", " + point.y + ") sums to " + point.sum());
        point.x = point.x * 2;
        label = label + "2";
        System.out.println(label + ": " + (point.x + point.y) + " and " + (point.sum() > 20 ? "big" : "small"));
    }
}
