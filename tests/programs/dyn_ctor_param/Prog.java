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
        Point p = new Point(3, 4);
        System.out.println(p.sum());
        p.x = p.x * 10;
        System.out.println(p.sum());
    }
}
