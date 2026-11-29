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
        Point p = new Point(1, 1);
        Object dx = 2;
        Object dy = -1;
        p.x = p.x + (Integer) dx;
        p.y = p.y + (Integer) dy;
        System.out.println(p.x + "," + p.y);
        Object q = new Point((Integer) dx * 3, (Integer) dy * 3);
        System.out.println(((Point) q).sum() + p.sum());
        dx = ((Point) q).x;
        System.out.println((Integer) dx - (Integer) dy);
    }
}
