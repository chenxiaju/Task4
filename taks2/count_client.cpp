#include <memory>
#include <iostream>
#include <string>
#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"
#include "count_action_pkg/action/count_up.hpp"

using CountUp = count_action_pkg::action::CountUp;
using GoalHandleCountUp = rclcpp_action::ClientGoalHandle<CountUp>;

class CountClient : public rclcpp::Node {
public:
  CountClient() : Node("count_client") {
    client_ = rclcpp_action::create_client<CountUp>(this, "count_up");
  }

  void send_goal(int target, bool cancel_on_third) {
    if (!client_->wait_for_action_server(std::chrono::seconds(5))) {
      RCLCPP_ERROR(this->get_logger(), "等待 Action 服务端超时");
      rclcpp::shutdown();
      return;
    }

    auto goal = CountUp::Goal();
    goal.target = target;

    auto options = rclcpp_action::Client<CountUp>::SendGoalOptions();

    options.goal_response_callback =
      [this](const GoalHandleCountUp::SharedPtr & goal_handle) {
        if (!goal_handle) {
          RCLCPP_ERROR(this->get_logger(), "目标被拒绝");
          rclcpp::shutdown();
        } else {
          RCLCPP_INFO(this->get_logger(), "目标被接受");
        }
      };

    auto feedback_counter = std::make_shared<int>(0);
    options.feedback_callback =
      [this, cancel_on_third, feedback_counter](GoalHandleCountUp::SharedPtr goal_handle,
                                                const std::shared_ptr<const CountUp::Feedback> feedback) {
        (*feedback_counter)++;
        RCLCPP_INFO(this->get_logger(), "收到反馈：current_count = %d", feedback->current_count);
        if (cancel_on_third && *feedback_counter == 3 && goal_handle) {
          RCLCPP_INFO(this->get_logger(), "第3次反馈后主动取消");
          client_->async_cancel_goal(goal_handle);
        }
      };

    options.result_callback =
      [this](const GoalHandleCountUp::WrappedResult & result) {
        switch (result.code) {
          case rclcpp_action::ResultCode::SUCCEEDED:
            RCLCPP_INFO(this->get_logger(), "SUCCEEDED, final_count=%d", result.result->final_count);
            break;
          case rclcpp_action::ResultCode::CANCELED:
            RCLCPP_INFO(this->get_logger(), "CANCELED, final_count=%d", result.result->final_count);
            break;
          case rclcpp_action::ResultCode::ABORTED:
            RCLCPP_ERROR(this->get_logger(), "ABORTED");
            break;
          default:
            RCLCPP_ERROR(this->get_logger(), "UNKNOWN");
            break;
        }
        rclcpp::shutdown();
      };

    client_->async_send_goal(goal, options);
  }

private:
  rclcpp_action::Client<CountUp>::SharedPtr client_;
};

int main(int argc, char** argv) {
  rclcpp::init(argc, argv);
  auto node = std::make_shared<CountClient>();

  int target = 5;
  bool cancel = false;
  if (argc >= 2) target = std::atoi(argv[1]);
  if (argc >= 3 && std::string(argv[2]) == "cancel") cancel = true;

  node->send_goal(target, cancel);
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}