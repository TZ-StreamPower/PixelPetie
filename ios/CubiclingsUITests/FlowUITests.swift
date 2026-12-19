import XCTest

/// Drives the real app on the simulator. `-reset` gives a brand-new office; `-timeShift N`
/// relaunches with the clock N seconds ahead, which is how we "wait" and "change the system time".
final class FlowUITests: XCTestCase {
    override func setUp() {
        continueAfterFailure = false
    }

    private func launch(_ extra: [String] = []) -> XCUIApplication {
        let app = XCUIApplication()
        app.launchArguments = ["-AppleLanguages", "(en)", "-AppleLocale", "en_US", "-morning"] + extra
        app.launch()
        return app
    }

    /// New office → 1-minute trial → free Office Cat → reminders prompt dismissed.
    private func finishTutorial() -> XCUIApplication {
        var app = launch(["-reset"])
        let clockIn = app.buttons["clockIn"]
        XCTAssertTrue(clockIn.waitForExistence(timeout: 10))
        XCTAssertTrue(clockIn.label.contains("1 min"), clockIn.label)
        clockIn.tap()
        XCTAssertTrue(app.staticTexts["focusTimer"].waitForExistence(timeout: 5))
        app.terminate()

        // Seventy seconds later the trial is over and the first coworker is waiting.
        app = launch(["-timeShift", "70"])
        let hire = app.buttons["hire"]
        XCTAssertTrue(hire.waitForExistence(timeout: 10))
        XCTAssertTrue(app.staticTexts["Office Cat"].exists)
        XCTAssertTrue(hire.label.contains("Hire for free"), hire.label)
        hire.tap()
        let notNow = app.buttons["Not now"]
        XCTAssertTrue(notNow.waitForExistence(timeout: 5))
        notNow.tap()
        return app
    }

    func testTutorialShiftAndPayslip() {
        let app = finishTutorial()
        let clockIn = app.buttons["clockIn"]
        XCTAssertTrue(clockIn.waitForExistence(timeout: 5))
        clockIn.tap()
        let clockOut = app.buttons["clockOut"]
        XCTAssertTrue(clockOut.waitForExistence(timeout: 5))
        let pause = app.buttons["pause"]
        XCTAssertEqual(pause.label, "Pause")
        pause.tap()
        XCTAssertTrue(NSPredicate(format: "label == 'Resume'").evaluate(with: pause) ||
                      pause.waitForLabel("Resume"), pause.label)
        clockOut.tap()
        XCTAssertTrue(app.staticTexts["PAYSLIP"].waitForExistence(timeout: 5))
        app.buttons["Done"].tap()
        XCTAssertTrue(app.buttons["openPayslip"].waitForExistence(timeout: 5))
    }

    /// PRD 4.1: kill the app mid-shift, come back after it ended → 25 minutes credited;
    /// jump the clock 3 hours ahead → still no more than the planned 25.
    func testKilledShiftCreditsPlannedMinutesOnly() {
        var app = finishTutorial()
        XCTAssertTrue(app.buttons["clockIn"].waitForExistence(timeout: 5))
        app.buttons["clockIn"].tap()  // default 25 minutes
        XCTAssertTrue(app.buttons["clockOut"].waitForExistence(timeout: 5))
        app.terminate()

        for shift in [70 + 25 * 60 + 10, 70 + 3 * 3600] {
            app = launch(["-timeShift", String(shift)])
            XCTAssertTrue(app.buttons["clockIn"].waitForExistence(timeout: 10), "shift should have ended")
            app.buttons["openPayslip"].tap()
            // 1-minute trial + 25-minute shift.
            XCTAssertTrue(app.staticTexts["26 min"].waitForExistence(timeout: 5), "after +\(shift)s")
            app.terminate()
        }
    }

    /// Work orders: add a to-do, close it, get the bonus; it shows on today's payslip.
    func testWorkOrderPaysBonus() {
        let app = finishTutorial()
        let card = app.buttons["workOrders"]
        if !card.waitForExistence(timeout: 5) || !card.isHittable { app.swipeUp() }
        XCTAssertTrue(card.waitForExistence(timeout: 5))
        card.tap()
        let field = app.textFields["newOrder"]
        XCTAssertTrue(field.waitForExistence(timeout: 5))
        field.tap()
        field.typeText("Expense report")
        app.buttons["addOrder"].tap()
        let order = app.buttons["Expense report"]
        XCTAssertTrue(order.waitForExistence(timeout: 5))
        order.tap()
        XCTAssertTrue(app.staticTexts["Closed today"].waitForExistence(timeout: 5))
        app.navigationBars.buttons["Done"].tap()  // not the keyboard's Done key
        let payslip = app.buttons["openPayslip"]
        XCTAssertTrue(payslip.waitForExistence(timeout: 5))
        payslip.tap()
        XCTAssertTrue(app.staticTexts["Work orders"].waitForExistence(timeout: 5))
    }

    /// Returning players can skip the trial shift; tips then explain the office one at a time.
    func testSkipTrialThenCoachTips() {
        let app = launch(["-reset"])
        let skip = app.buttons["skipTrial"]
        XCTAssertTrue(skip.waitForExistence(timeout: 10))
        skip.tap()
        let hire = app.buttons["hire"]
        XCTAssertTrue(hire.waitForExistence(timeout: 5))
        XCTAssertTrue(hire.label.contains("Hire for free"), hire.label)
        hire.tap()
        let notNow = app.buttons["Not now"]
        XCTAssertTrue(notNow.waitForExistence(timeout: 5))
        notNow.tap()
        let gotIt = app.buttons["dismissTip"]
        XCTAssertTrue(gotIt.waitForExistence(timeout: 5))  // conveyor tip
        gotIt.tap()
        XCTAssertTrue(gotIt.waitForExistence(timeout: 5))  // work orders tip
        gotIt.tap()
        XCTAssertFalse(gotIt.waitForExistence(timeout: 2))  // the payslip tip waits for a real shift
    }

    func testLockedCandidateOpensUnlockPage() {
        let app = launch(["-reset", "-unlock"])
        XCTAssertTrue(app.staticTexts["Full game"].waitForExistence(timeout: 10))
        XCTAssertTrue(app.buttons["Restore purchases"].exists)
        app.buttons["Close"].tap()
        XCTAssertTrue(app.buttons["clockIn"].waitForExistence(timeout: 5))
    }
}

private extension XCUIElement {
    func waitForLabel(_ label: String, timeout: TimeInterval = 3) -> Bool {
        let expectation = XCTNSPredicateExpectation(predicate: NSPredicate(format: "label == %@", label), object: self)
        return XCTWaiter.wait(for: [expectation], timeout: timeout) == .completed
    }
}
