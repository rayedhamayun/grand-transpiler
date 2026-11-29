class Circle {
    int r;

    Circle(int r) {
        this.r = r;
    }

    int area() {
        return 3 * r * r;
    }

    String name() {
        return "circle";
    }
}

class Square {
    int side;

    Square(int side) {
        this.side = side;
    }

    int area() {
        return side * side;
    }

    String name() {
        return "square";
    }
}

class Triangle {
    int base;
    int height;

    Triangle(int base, int height) {
        this.base = base;
        this.height = height;
    }

    int area() {
        return base * height / 2;
    }

    String name() {
        return "triangle";
    }
}

public class Prog {
    static Object make(int i) {
        if (i % 3 == 0) {
            return new Circle(i + 1);
        }
        if (i % 3 == 1) {
            return new Square(i);
        }
        return new Triangle(i, 4);
    }

    public static void run() {
        for (int i = 0; i < 6; i++) {
            Object shape = make(i);
            if (shape instanceof Circle) {
                System.out.println(((Circle) shape).name() + " " + ((Circle) shape).area());
            } else if (shape instanceof Square) {
                System.out.println(((Square) shape).name() + " " + ((Square) shape).area());
            } else {
                System.out.println(((Triangle) shape).name() + " " + ((Triangle) shape).area());
            }
        }
    }
}
